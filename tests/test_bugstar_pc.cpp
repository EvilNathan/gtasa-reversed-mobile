// Host tests for CBugstarPC. No device, no game process.
// ReadConfigData opens "bugstar.cnf" in the cwd, so each case runs
// in a fresh temp dir. CBugstarInterface (already reversed in
// Bugstar/BugstarInterface.cpp) gets weak doubles below so this
// test links standalone; the real file overrides them when linked.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include <unistd.h>

#include "../source/game/Bugstar/BugstarPC.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static int failures = 0;

// ---- weak doubles: CBugstarInterface, already reversed ------------
__attribute__((weak)) CBugstarInterface::CBugstarInterface(
    CBugstarNetwork* network)
    : m_network(network) {}
__attribute__((weak)) CBugstarInterface::~CBugstarInterface() {}
__attribute__((weak)) void CBugstarInterface::Init() {}
__attribute__((weak)) void CBugstarInterface::Term() {}
// Faithful-enough copy of the reversed ParseParameterLine: key up
// to ':', spaces skipped, value up to '\n'.
__attribute__((weak)) void CBugstarInterface::ParseParameterLine(
    char* param) {
    char buff[100];
    int i;
    for (i = 0; param[i] != ':'; i++)
        buff[i] = param[i];
    buff[i] = '\0';
    int ti = i + 1;
    char* dst = nullptr;
    if (!std::strcmp(buff, "target_ip"))
        dst = m_target_ip;
    else if (!std::strcmp(buff, "target_name"))
        dst = m_target_name;
    else if (!std::strcmp(buff, "user_name"))
        dst = m_user_name;
    else if (!std::strcmp(buff, "method"))
        dst = m_method;
    if (!dst)
        return;
    while (param[ti] == ' ')
        ti++;
    for (i = 0; param[ti] != '\n'; i++, ti++)
        dst[i] = param[ti];
    dst[i] = '\0';
}

// Records the lines ReadConfigData hands to the virtual
// ParseParameterLine, newline and all.
struct RecordingPC : CBugstarPC {
    RecordingPC() : CBugstarPC(nullptr) {}
    std::string lines[8];
    int calls = 0;
    void ParseParameterLine(char* param) override {
        if (calls < 8)
            lines[calls] = param;
        ++calls;
    }
};

// Counts virtual ReadConfigData dispatch from Init.
struct CountingPC : CBugstarPC {
    CountingPC() : CBugstarPC(nullptr) {}
    int calls = 0;
    unsigned int port_seen = 0;
    void ReadConfigData() override {
        ++calls;
        port_seen = m_port;
    }
};

static void EnterTempDir(char* tmpl) {
    CHECK(mkdtemp(tmpl) != nullptr);
    CHECK(chdir(tmpl) == 0);
}

static void WriteConfig(const char* text) {
    std::FILE* f = std::fopen("bugstar.cnf", "w");
    CHECK(f != nullptr);
    if (f) {
        std::fputs(text, f);
        std::fclose(f);
    }
}

int main() {
    char home[4096];
    CHECK(getcwd(home, sizeof(home)) != nullptr);

    // Init: m_port = 3490 first, then virtual ReadConfigData.
    {
        CountingPC pc;
        pc.m_port = 1;
        pc.CBugstarPC::Init();
        CHECK(pc.calls == 1);
        CHECK(pc.port_seen == 3490);
        CHECK(pc.m_port == 3490);
    }

    // Missing bugstar.cnf: ReadConfigData returns, members and
    // (via Init) the hard-coded port still set. The leaked buffer
    // is not observable here.
    {
        char dir[] = "/tmp/bugstar_pc_XXXXXX";
        EnterTempDir(dir);
        CBugstarPC pc(nullptr);
        std::strcpy(pc.m_target_ip, "old");
        pc.Init();
        CHECK(pc.m_port == 3490);
        CHECK(std::strcmp(pc.m_target_ip, "old") == 0);
        CHECK(chdir(home) == 0);
        rmdir(dir);
    }

    // Four lines parsed into the base members; a 5th line is
    // never read.
    {
        char dir[] = "/tmp/bugstar_pc_XXXXXX";
        EnterTempDir(dir);
        WriteConfig("target_ip: 192.168.0.1\n"
                    "target_name: host\n"
                    "user_name: bob smith\n"
                    "method: POST\n"
                    "method: DELETE\n");
        CBugstarPC pc(nullptr);
        pc.ReadConfigData();
        CHECK(std::strcmp(pc.m_target_ip, "192.168.0.1") == 0);
        CHECK(std::strcmp(pc.m_target_name, "host") == 0);
        CHECK(std::strcmp(pc.m_user_name, "bob smith") == 0);
        CHECK(std::strcmp(pc.m_method, "POST") == 0);
        std::remove("bugstar.cnf");
        CHECK(chdir(home) == 0);
        rmdir(dir);
    }

    // Lines reach ParseParameterLine with the trailing '\n' kept
    // (NUL after it), exactly four of them, empty line included.
    {
        char dir[] = "/tmp/bugstar_pc_XXXXXX";
        EnterTempDir(dir);
        WriteConfig("a: 1\n\nc: 3\nd: 4\ne: 5\n");
        RecordingPC pc;
        pc.ReadConfigData();
        CHECK(pc.calls == 4);
        CHECK(pc.lines[0] == "a: 1\n");
        CHECK(pc.lines[1] == "\n");
        CHECK(pc.lines[2] == "c: 3\n");
        CHECK(pc.lines[3] == "d: 4\n");
        std::remove("bugstar.cnf");
        CHECK(chdir(home) == 0);
        rmdir(dir);
    }

    if (failures == 0)
        std::printf("test_bugstar_pc: all checks passed\n");
    return failures ? 1 : 0;
}
