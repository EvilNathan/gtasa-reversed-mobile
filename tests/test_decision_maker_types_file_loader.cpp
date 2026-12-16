// Host tests for CDecisionMakerTypesFileLoader (reversed, NOT
// verified on device). Already-reversed externals (CFileMgr,
// CDecisionMakerTypes, CDecision::SetDefault/Set/From/
// operator=) are stubbed weak, out-of-line; the not-yet-
// reversed CDecisionMaker ctor is stubbed strong, only in this
// test. No libc/std::/new/delete/vtable/typeinfo stubs, no
// vptr assertions.
#undef NDEBUG
#include "../source/game/Peds/DecisionMakerTypesFileLoader.h"
#include "../source/game/Core/FileMgr.h"

#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

// ---- fixture state ----
static std::vector<std::string> events;
static std::map<std::string, std::vector<std::string>> files;
static std::map<unsigned long long, std::size_t> readPos;
static std::map<unsigned long long, std::string> openNames;
static unsigned long long nextHandle = 100;
static int cntMakerCtor = 0, cntTypesCtor = 0;
static int cntSetDefault = 0, cntFrom = 0, cntSet = 0;
static int cntAssign = 0;
static int32 lastTasks[6];
static float lastProbs[6][4];
static int32 lastBools[6][2];

// ---- strong stub: not yet reversed ----
CDecisionMaker::CDecisionMaker() {
    ++cntMakerCtor;
    std::memset(static_cast<void*>(this), 0, sizeof(*this));
}

// ---- weak stubs: already reversed ----
__attribute__((weak)) CDecisionMakerTypes::CDecisionMakerTypes()
    : m_iNoOfDecisionMakers(0) {
    ++cntTypesCtor;
    std::memset(static_cast<void*>(m_decisionMakers), 0,
                sizeof(m_decisionMakers));
    std::memset(m_eventIndices, 0, sizeof(m_eventIndices));
    std::memset(
        static_cast<void*>(&m_defaultRandomPedDecisionMaker), 0,
                sizeof(CDecisionMaker) * 5);
}
__attribute__((weak)) void
CDecisionMakerTypes::LoadEventIndices() {
    events.push_back("loadEventIndices");
}
__attribute__((weak)) void
CDecisionMakerTypes::RemoveDecisionMaker(int32 slot) {
    events.push_back("remove:" + std::to_string(slot));
    if (m_bIsActive[slot]) {
        m_bIsActive[slot] = false;
        m_types[slot] = 0;
        --m_iNoOfDecisionMakers;
    }
}
__attribute__((weak)) int32 CDecisionMakerTypes::AddDecisionMaker(
    const CDecisionMaker& maker, uint8 type, uint8 flag,
    int32 slot) {
    events.push_back("add:" + std::to_string(type) + ":" +
                     std::to_string(flag) + ":" +
                     std::to_string(slot) + ":task" +
                     std::to_string(
                         maker.m_decisions[0].m_tasks[0]));
    const int32 first = flag ? 15 : 0;
    const int32 last = flag ? 20 : 15;
    for (int32 i = first; i < last; ++i) {
        if ((slot == -1 && !m_bIsActive[i]) ||
            (slot > 0 && slot == i)) {
            m_bIsActive[i] = true;
            m_types[i] = type;
            std::memcpy(static_cast<void*>(&m_decisionMakers[i]),
                        &maker,
                        sizeof(CDecisionMaker));
            ++m_iNoOfDecisionMakers;
            return i;
        }
    }
    return -1;
}
__attribute__((weak)) CDecision&
CDecision::operator=(const CDecision& src) {
    ++cntAssign;
    std::memcpy(this, &src, sizeof(*this));
    return *this;
}
void Decision_SetDefault(CDecision*)
    asm("_ZN9CDecision10SetDefaultEv");
__attribute__((weak)) void Decision_SetDefault(CDecision* d) {
    ++cntSetDefault;
    for (int i = 0; i < 6; ++i)
        d->m_tasks[i] = -1;
    std::memset(d->m_probs, 0,
                sizeof(d->m_probs) + sizeof(d->m_bools));
}
void Decision_From(CDecision*, const CDecision&)
    asm("_ZN9CDecision4FromERKS_");
__attribute__((weak)) void Decision_From(CDecision* d,
                                         const CDecision& src) {
    ++cntFrom;
    std::memcpy(static_cast<void*>(d), &src, sizeof(*d));
}
void Decision_Set(CDecision*, int32*, float (*)[4],
                  int32 (*)[2], float (*)[6])
    asm("_ZN9CDecision3SetEPiPA4_fPA2_iPA6_f");
__attribute__((weak)) void Decision_Set(CDecision* d,
                                        int32* tasks,
                                        float (*probs)[4],
                                        int32 (*bools)[2],
                                        float (*)[6]) {
    ++cntSet;
    std::memcpy(lastTasks, tasks, sizeof(lastTasks));
    std::memcpy(lastProbs, probs, sizeof(lastProbs));
    std::memcpy(lastBools, bools, sizeof(lastBools));
    for (int i = 0; i < 6; ++i) {
        d->m_tasks[i] = tasks[i];
        for (int j = 0; j < 4; ++j)
            d->m_probs[i][j] =
                static_cast<uint8>(static_cast<int32>(probs[i][j]));
        d->m_bools[i][0] = bools[i][0] != 0;
        d->m_bools[i][1] = bools[i][1] != 0;
    }
}
__attribute__((weak)) void CFileMgr::SetDir(const char* dir) {
    events.push_back(std::string("setDir:") + dir);
}
__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(const char* name, const char* mode) {
    events.push_back(std::string("open:") + name + ":" + mode);
    if (!files.count(name))
        return 0;
    const unsigned long long handle = nextHandle++;
    openNames[handle] = name;
    readPos[handle] = 0;
    return handle;
}
__attribute__((weak)) bool
CFileMgr::ReadLine(unsigned long long file, char* buf, int32 size) {
    CHECK(size == 512);
    const auto& lines = files[openNames[file]];
    if (readPos[file] >= lines.size())
        return false;
    std::strcpy(buf, lines[readPos[file]++].c_str());
    return true;
}
__attribute__((weak)) int32
CFileMgr::CloseFile(unsigned long long file) {
    events.push_back("close:" + openNames[file]);
    return 0;
}

// ---- data statics owned by CDecisionMakerTypes (strong) ----
bool CDecisionMakerTypes::m_bIsActive[20];
uint16 CDecisionMakerTypes::ScriptReferenceIndex[20];
uint8 CDecisionMakerTypes::m_types[20];
CDecisionMakerTypes* CDecisionMakerTypes::m_pPedDecisionTypes;

using Loader = CDecisionMakerTypesFileLoader;

// One data line: event, unused, then per row task,
// probs in file order (col2,col3,col1,col0), bools in file
// order (bool1,bool0), six unused floats.
static std::string Line(int32 event, int32 task0) {
    std::string s = std::to_string(event) + ", 777";
    for (int r = 0; r < 6; ++r) {
        s += ", " + std::to_string(task0 + r);
        // file probs: col2=30+r, col3=40+r, col1=20+r, col0=10+r
        s += ", " + std::to_string(30 + r) + ", " +
             std::to_string(40 + r) + ", " +
             std::to_string(20 + r) + ", " +
             std::to_string(10 + r);
        s += ", 1, 0"; // bool1=1, bool0=0
        s += ", 1, 2, 3, 4, 5, 6";
    }
    return s;
}

static void ResetTypes() {
    delete CDecisionMakerTypes::m_pPedDecisionTypes;
    CDecisionMakerTypes::m_pPedDecisionTypes = nullptr;
    std::memset(CDecisionMakerTypes::m_bIsActive, 0, 20);
    std::memset(CDecisionMakerTypes::m_types, 0, 20);
    events.clear();
    files.clear();
    readPos.clear();
    openNames.clear();
}

int main() {
    CHECK(sizeof(Loader) == 1);

    // ---- name tables ----
    const char* pedNames[5] = {"m_empty.ped", "m_norm.ped",
                               "m_tough.ped", "m_weak.ped",
                               "m_steal.ped"};
    for (int i = 0; i < 5; ++i) {
        char buf[64] = {};
        Loader::GetPedDMName(i, buf);
        CHECK(std::strcmp(buf, pedNames[i]) == 0);
    }
    char buf[64] = {};
    Loader::GetGrpDMName(0, buf);
    CHECK(std::strcmp(buf, "MISSION.grp") == 0);

    // ---- lazy singleton + Unload/ReStart ----
    ResetTypes();
    cntTypesCtor = 0;
    Loader::UnloadDecisionMaker(3);
    CHECK(cntTypesCtor == 1);
    CHECK(CDecisionMakerTypes::m_pPedDecisionTypes != nullptr);
    Loader::ReStart();
    std::vector<std::string> expected = {"remove:3"};
    for (int i = 10; i < 20; ++i)
        expected.push_back("remove:" + std::to_string(i));
    CHECK(events == expected);
    CHECK(cntTypesCtor == 1); // singleton reused

    // ---- LoadDecisionMaker(name, maker): missing file ----
    ResetTypes();
    CDecisionMaker maker;
    CHECK(!Loader::LoadDecisionMaker("nope.ped", maker));
    expected = {"setDir:data\\decision\\allowed\\",
                "open:nope.ped:r", "setDir:"};
    CHECK(events == expected);

    // ---- header only: true, closed, nothing parsed ----
    ResetTypes();
    files["empty.ped"] = {"header"};
    cntSet = 0;
    CHECK(Loader::LoadDecisionMaker("empty.ped", maker));
    CHECK(cntSet == 0);
    CHECK(events.back() == "close:empty.ped");

    // ---- two data lines, event-index mapping, column order --
    ResetTypes();
    files["x.ped"] = {"header", Line(5, 100), Line(6, 200)};
    // Force singleton creation, then set the index map.
    Loader::UnloadDecisionMaker(0);
    auto* types = CDecisionMakerTypes::m_pPedDecisionTypes;
    for (int i = 0; i < 96; ++i)
        types->m_eventIndices[i] = i;
    types->m_eventIndices[5] = 7;
    types->m_eventIndices[6] = 8;
    cntSet = cntAssign = 0;
    CHECK(Loader::LoadDecisionMaker("x.ped", maker));
    CHECK(cntSet == 2 && cntAssign == 2);
    CHECK(maker.m_decisions[7].m_tasks[0] == 100);
    CHECK(maker.m_decisions[7].m_tasks[5] == 105);
    CHECK(maker.m_decisions[8].m_tasks[0] == 200);
    // Last line recorded: probs columns unscrambled.
    CHECK(lastTasks[0] == 200 && lastTasks[5] == 205);
    CHECK(lastProbs[0][0] == 10 && lastProbs[0][1] == 20);
    CHECK(lastProbs[0][2] == 30 && lastProbs[0][3] == 40);
    CHECK(lastProbs[5][0] == 15 && lastProbs[5][3] == 45);
    CHECK(lastBools[0][0] == 0 && lastBools[0][1] == 1);
    CHECK(maker.m_decisions[8].m_probs[0][0] == 10);
    CHECK(maker.m_decisions[8].m_probs[0][3] == 40);
    CHECK(!maker.m_decisions[8].m_bools[0][0]);
    CHECK(maker.m_decisions[8].m_bools[0][1]);

    // ---- LoadDecisionMaker(name,type,flag,slot) forwarding --
    ResetTypes();
    files["y.grp"] = {"header", Line(0, 300)};
    Loader::UnloadDecisionMaker(0);
    types = CDecisionMakerTypes::m_pPedDecisionTypes;
    for (int i = 0; i < 96; ++i)
        types->m_eventIndices[i] = i;
    events.clear();
    CHECK(Loader::LoadDecisionMaker("y.grp", 1, 1, 17) == 17);
    CHECK(CDecisionMakerTypes::m_bIsActive[17]);
    CHECK(CDecisionMakerTypes::m_types[17] == 1);
    CHECK(types->m_decisionMakers[17].m_decisions[0].m_tasks[0] ==
          300);
    CHECK(events.back() == "add:1:1:17:task300");
    // Missing file still registers the scratch maker (quirk).
    CHECK(Loader::LoadDecisionMaker("gone.ped", 0, 0, -1) == 0);
    CHECK(CDecisionMakerTypes::m_bIsActive[0]);
    CHECK(types->m_decisionMakers[0].m_decisions[0].m_tasks[0] ==
          0); // default-constructed scratch maker

    // ---- LoadDefaultDecisionMaker end to end ----
    ResetTypes();
    const char* defaultFiles[5] = {"RANDOM.ped", "m_norm.ped",
                                   "m_plyr.ped", "RANDOM.grp",
                                   "MISSION.grp"};
    const char* slotFiles[10] = {
        "GangMbr.ped", "Cop.ped",    "R_Norm.ped", "R_Tough.ped",
        "R_Weak.ped",  "Fireman.ped", "m_empty.ped", "Indoors.ped",
        "RANDOM.grp",  "RANDOM2.grp",
    };
    for (int i = 0; i < 5; ++i)
        files[defaultFiles[i]] = {"header", Line(0, 100 + i)};
    for (int i = 0; i < 10; ++i)
        if (!files.count(slotFiles[i]))
            files[slotFiles[i]] = {"header", Line(0, 200 + i)};
    files["RANDOM.grp"] = {"header", Line(0, 108)};
    cntSetDefault = cntFrom = cntSet = 0;
    Loader::LoadDefaultDecisionMaker();
    types = CDecisionMakerTypes::m_pPedDecisionTypes;
    CHECK(types != nullptr);
    CHECK(!events.empty() && events[0] == "loadEventIndices");
    int removes = 0;
    for (const auto& e : events)
        if (e.rfind("remove:", 0) == 0)
            ++removes;
    CHECK(removes == 20);
    CHECK(cntSetDefault == 5 * 41);
    CHECK(cntFrom == 5 * 41);
    CHECK(cntSet == 15); // 5 defaults + 10 slot files
    // Defaults landed (event indices are identity-zero here:
    // the stub ctor zeroes them, so decision 0 is written).
    CHECK(types->m_defaultRandomPedDecisionMaker.m_decisions[0]
              .m_tasks[0] == 100);
    CHECK(types->m_defaultMissionPedDecisionMaker.m_decisions[0]
              .m_tasks[0] == 101);
    CHECK(types->m_defaultPlayerPedDecisionMaker.m_decisions[0]
              .m_tasks[0] == 102);
    CHECK(types->m_defaultRandomPedGroupDecisionMaker
              .m_decisions[0]
              .m_tasks[0] == 108);
    CHECK(types->m_defaultMissionPedGroupDecisionMaker
              .m_decisions[0]
              .m_tasks[0] == 104);
    // Slots 0-7 ped type 0, 8-9 group type 1.
    for (int i = 0; i < 10; ++i) {
        CHECK(CDecisionMakerTypes::m_bIsActive[i]);
        CHECK(CDecisionMakerTypes::m_types[i] == (i < 8 ? 0 : 1));
    }
    for (int i = 10; i < 20; ++i)
        CHECK(!CDecisionMakerTypes::m_bIsActive[i]);
    CHECK(types->m_iNoOfDecisionMakers == 10);
    CHECK(types->m_decisionMakers[0].m_decisions[0].m_tasks[0] ==
          200);
    CHECK(types->m_decisionMakers[7].m_decisions[0].m_tasks[0] ==
          207);
    CHECK(types->m_decisionMakers[9].m_decisions[0].m_tasks[0] ==
          209);

    if (failures == 0)
        std::printf("all decision maker types file loader tests "
                    "passed\n");
    return failures ? 1 : 0;
}
