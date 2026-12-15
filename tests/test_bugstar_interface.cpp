// Host tests for CBugstarInterface. No device, no game process.
// The network is a scripted fake; CBug (already reversed in
// Bugstar/Bug.cpp) gets weak test doubles below that produce the
// same field-record bytes, so this test links standalone and also
// passes when the real Bug.cpp is linked instead.
#include <cstdio>
#include <cstring>

#include "../source/game/Bugstar/Bug.h"
#include "../source/game/Bugstar/BugstarInterface.h"
#include "../source/game/Network/NetworkPC.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak doubles: CBug, already reversed in Bugstar/Bug.cpp -----
static void StubAppend(CBug& bug, const void* data, unsigned int size) {
    char* tmp = new char[bug.m_buff_size + size];
    std::memcpy(tmp, bug.m_buff, bug.m_buff_size);
    std::memcpy(tmp + bug.m_buff_size, data, size);
    delete[] static_cast<char*>(bug.m_buff);
    bug.m_buff = tmp;
    bug.m_buff_size += size;
}

static void StubSetField(CBug& bug, int id, const void* data,
                         unsigned int size) {
    StubAppend(bug, &id, 4);
    StubAppend(bug, &size, 4);
    StubAppend(bug, data, size);
}

__attribute__((weak)) void CBug::SetOwner(const char* val) {
    StubSetField(*this, BUG_ASSIGNED_TO, val,
                 static_cast<unsigned int>(std::strlen(val)));
}
__attribute__((weak)) void CBug::SetPlatform(unsigned int val) {
    char value[64];
    std::sprintf(value, "%d", static_cast<int>(val));
    StubSetField(*this, BUG_REP_PLATFORM, value,
                 static_cast<unsigned int>(std::strlen(value)));
}
__attribute__((weak)) void CBug::SetProduct(const char* val) {
    StubSetField(*this, BUG_PRODUCT, val,
                 static_cast<unsigned int>(std::strlen(val)));
}
__attribute__((weak)) void CBug::BeginField(const char* name,
                                            const char* dtype) {
    int name_len = static_cast<int>(std::strlen(name));
    int type_len = static_cast<int>(std::strlen(dtype));
    // {name_len, name, type_len, type} as one BUG_CUSTOMFIELDS record.
    char tmp[256];
    std::memcpy(tmp, &name_len, 4);
    std::memcpy(tmp + 4, name, name_len);
    std::memcpy(tmp + 4 + name_len, &type_len, 4);
    std::memcpy(tmp + 8 + name_len, dtype, type_len);
    StubSetField(*this, BUG_CUSTOMFIELDS, tmp,
                 static_cast<unsigned int>(name_len + type_len + 8));
}
__attribute__((weak)) void CBug::AddCustomFieldData(void* data,
                                                    unsigned int size) {
    StubAppend(*this, &size, 4);
    StubAppend(*this, data, size);
}
__attribute__((weak)) void CBug::EndCustomFieldData() {
    int tmp = 0;
    StubAppend(*this, &tmp, 4);
}
__attribute__((weak)) void CBug::ClearBugBuffer() {
    if (m_buff) {
        delete[] static_cast<char*>(m_buff);
        m_buff = nullptr;
        m_buff_size = 0;
    }
}
__attribute__((weak)) void* CBug::GetMessage() { return m_buff; }
__attribute__((weak)) unsigned int CBug::GetMessageSize() {
    return m_buff_size;
}

// ---- scripted fake network ----------------------------------------
struct FakeNetwork : CBugstarNetwork {
    unsigned int connect_result = 7;
    int connect_calls = 0;
    unsigned int connect_port = 0;
    char* connect_ip = nullptr;
    int disconnect_calls = 0;
    int disconnect_arg = -1;

    // Concatenated SendBytes payloads.
    unsigned char sent[8192];
    unsigned int sent_size = 0;
    int send_calls = 0;
    int send_socket = -1;

    // RecvBytes script: step k optionally copies src[0..n) into the
    // destination (n == 0 records the pointer but writes nothing,
    // which is how the RecvData void** quirk is observed safely).
    struct RecvStep {
        const void* src;
        unsigned long n;
    };
    RecvStep recv_steps[8] = {};
    int recv_step_count = 0;
    int recv_calls = 0;
    void* recv_ptrs[8] = {};
    unsigned long recv_lens[8] = {};
    int recv_socket = -1;

    unsigned int Connect(unsigned int port, char* ip) override {
        ++connect_calls;
        connect_port = port;
        connect_ip = ip;
        return connect_result;
    }
    unsigned int Disconnect(int socket) override {
        ++disconnect_calls;
        disconnect_arg = socket;
        return 1;
    }
    int SendBytes(int socket, void* data, unsigned long size) override {
        ++send_calls;
        send_socket = socket;
        std::memcpy(sent + sent_size, data, size);
        sent_size += static_cast<unsigned int>(size);
        return static_cast<int>(size);
    }
    int RecvBytes(int socket, void* data, unsigned long size) override {
        recv_socket = socket;
        if (recv_calls < 8) {
            recv_ptrs[recv_calls] = data;
            recv_lens[recv_calls] = size;
        }
        if (recv_calls < recv_step_count) {
            const RecvStep& step = recv_steps[recv_calls];
            if (step.n)
                std::memcpy(data, step.src, step.n);
        }
        ++recv_calls;
        return static_cast<int>(size);
    }
};

struct TestInterface : CBugstarInterface {
    explicit TestInterface(CBugstarNetwork* net)
        : CBugstarInterface(net) {}
    int read_config_calls = 0;
    void ReadConfigData() override { ++read_config_calls; }
};

static unsigned int ReadU32(const unsigned char* p) {
    unsigned int v;
    std::memcpy(&v, p, 4);
    return v;
}

// One SendData frame at *off: {size, payload[size], 0}.
static void CheckFrame(const FakeNetwork& net, unsigned int& off,
                       const void* payload, unsigned int size) {
    CHECK(off + 4 + size + 4 <= net.sent_size);
    if (off + 4 + size + 4 > net.sent_size)
        return;
    CHECK(ReadU32(net.sent + off) == size);
    CHECK(std::memcmp(net.sent + off + 4, payload, size) == 0);
    CHECK(ReadU32(net.sent + off + 4 + size) == 0);
    off += 4 + size + 4;
}

// One CBug field record inside a message buffer at *off.
static void CheckField(const unsigned char* msg, unsigned int msg_size,
                       unsigned int& off, int id, const void* payload,
                       unsigned int size) {
    CHECK(off + 8 + size <= msg_size);
    if (off + 8 + size > msg_size)
        return;
    CHECK(static_cast<int>(ReadU32(msg + off)) == id);
    CHECK(ReadU32(msg + off + 4) == size);
    CHECK(std::memcmp(msg + off + 8, payload, size) == 0);
    off += 8 + size;
}

static void CheckStringField(const unsigned char* msg,
                             unsigned int msg_size, unsigned int& off,
                             int id, const char* payload) {
    CheckField(msg, msg_size, off, id, payload,
               static_cast<unsigned int>(std::strlen(payload)));
}

// BeginField record + AddCustomFieldData + EndCustomFieldData.
static void CheckCustomField(const unsigned char* msg,
                             unsigned int msg_size, unsigned int& off,
                             const char* name, const char* dtype,
                             const void* data, unsigned int size) {
    unsigned char begin[256];
    int name_len = static_cast<int>(std::strlen(name));
    int type_len = static_cast<int>(std::strlen(dtype));
    std::memcpy(begin, &name_len, 4);
    std::memcpy(begin + 4, name, name_len);
    std::memcpy(begin + 4 + name_len, &type_len, 4);
    std::memcpy(begin + 8 + name_len, dtype, type_len);
    CheckField(msg, msg_size, off, BUG_CUSTOMFIELDS, begin,
               static_cast<unsigned int>(name_len + type_len + 8));
    CHECK(off + 4 + size + 4 <= msg_size);
    if (off + 4 + size + 4 > msg_size)
        return;
    CHECK(ReadU32(msg + off) == size);
    CHECK(std::memcmp(msg + off + 4, data, size) == 0);
    CHECK(ReadU32(msg + off + 4 + size) == 0);
    off += 4 + size + 4;
}

int main() {
    // Ctor stores only the network; Init/Term are no-ops; the pure
    // virtual dispatches to the derived class.
    {
        FakeNetwork net;
        TestInterface iface(&net);
        CHECK(iface.m_network == &net);
        iface.m_port = 1234;
        iface.m_socket = 55;
        std::strcpy(iface.m_method, "GET");
        iface.CBugstarInterface::Init();
        iface.CBugstarInterface::Term();
        CHECK(iface.m_port == 1234);
        CHECK(iface.m_socket == 55);
        CHECK(std::strcmp(iface.m_method, "GET") == 0);
        CBugstarInterface* base = &iface;
        base->ReadConfigData();
        CHECK(iface.read_config_calls == 1);
    }

    // SendData framing: {size, payload, 0} on the current socket.
    {
        FakeNetwork net;
        TestInterface iface(&net);
        iface.m_socket = 42;
        char payload[] = "hello";
        iface.SendData(payload, 5);
        CHECK(net.send_calls == 3);
        CHECK(net.send_socket == 42);
        unsigned int off = 0;
        CheckFrame(net, off, payload, 5);
        CHECK(off == net.sent_size);
    }

    // SendMsg success: connect(port, m_target_ip), two frames
    // (msg_id, then data), disconnect, socket reset, return 0.
    {
        FakeNetwork net;
        net.connect_result = 9;
        TestInterface iface(&net);
        iface.m_port = 7777;
        std::strcpy(iface.m_target_ip, "10.0.0.1");
        char payload[] = "abc";
        CHECK(iface.SendMsg(1000, payload, 3) == 0);
        CHECK(net.connect_calls == 1);
        CHECK(net.connect_port == 7777);
        CHECK(net.connect_ip == iface.m_target_ip);
        CHECK(net.send_socket == 9);
        unsigned int off = 0;
        unsigned int msg_id = 1000;
        CheckFrame(net, off, &msg_id, 4);
        CheckFrame(net, off, payload, 3);
        CHECK(off == net.sent_size);
        CHECK(net.disconnect_calls == 1);
        CHECK(net.disconnect_arg == 9);
        CHECK(iface.m_socket == 0);
    }

    // SendMsg connect failure: quirk — still returns 0, sends
    // nothing, never disconnects.
    {
        FakeNetwork net;
        net.connect_result = 0;
        TestInterface iface(&net);
        char payload[] = "abc";
        CHECK(iface.SendMsg(0, payload, 3) == 0);
        CHECK(net.send_calls == 0);
        CHECK(net.disconnect_calls == 0);
        CHECK(iface.m_socket == 0);
    }

    // RecvData happy path, observing the void** quirk: the payload
    // RecvBytes destination is the address of the caller's pointer
    // variable, not the allocated buffer. The fake writes nothing
    // for that step, so *data keeps the allocation.
    {
        FakeNetwork net;
        TestInterface iface(&net);
        iface.m_socket = 42;
        unsigned int payload_size = 6;
        unsigned int terminator = 0;
        net.recv_steps[0] = {&payload_size, 4};
        net.recv_steps[1] = {nullptr, 0};
        net.recv_steps[2] = {&terminator, 4};
        net.recv_step_count = 3;
        void* data = nullptr;
        unsigned int size = 0;
        iface.RecvData(&data, &size);
        CHECK(net.recv_calls == 3);
        CHECK(net.recv_socket == 42);
        CHECK(net.recv_lens[0] == 4);
        CHECK(net.recv_ptrs[1] == static_cast<void*>(&data));
        CHECK(net.recv_lens[1] == 6);
        CHECK(net.recv_lens[2] == 4);
        CHECK(data != nullptr);
        CHECK(size == 6);
        delete[] static_cast<char*>(data);
    }

    // RecvData nonzero terminator: buffer freed (operator delete),
    // outputs nulled.
    {
        FakeNetwork net;
        TestInterface iface(&net);
        iface.m_socket = 42;
        unsigned int payload_size = 6;
        unsigned int terminator = 1;
        net.recv_steps[0] = {&payload_size, 4};
        net.recv_steps[1] = {nullptr, 0};
        net.recv_steps[2] = {&terminator, 4};
        net.recv_step_count = 3;
        void* data = nullptr;
        unsigned int size = 0;
        iface.RecvData(&data, &size);
        CHECK(data == nullptr);
        CHECK(size == 0);
    }

    // RecvData zero size word: outputs untouched, one recv only.
    {
        FakeNetwork net;
        TestInterface iface(&net);
        iface.m_socket = 42;
        unsigned int payload_size = 0;
        net.recv_steps[0] = {&payload_size, 4};
        net.recv_step_count = 1;
        int sentinel = 0;
        void* data = &sentinel;
        unsigned int size = 123;
        iface.RecvData(&data, &size);
        CHECK(net.recv_calls == 1);
        CHECK(data == &sentinel);
        CHECK(size == 123);
    }

    // ParseParameterLine: all four keys, space skipping, value
    // stops at '\n', unknown key and empty value.
    {
        FakeNetwork net;
        TestInterface iface(&net);
        std::strcpy(iface.m_target_ip, "old");
        std::strcpy(iface.m_target_name, "old");
        std::strcpy(iface.m_user_name, "old");
        std::strcpy(iface.m_method, "old");

        char line1[] = "target_ip:   192.168.0.1:80\nignored";
        iface.CBugstarInterface::ParseParameterLine(line1);
        CHECK(std::strcmp(iface.m_target_ip, "192.168.0.1:80") == 0);

        char line2[] = "target_name:host\n";
        iface.CBugstarInterface::ParseParameterLine(line2);
        CHECK(std::strcmp(iface.m_target_name, "host") == 0);

        char line3[] = "user_name: bob smith\n";
        iface.CBugstarInterface::ParseParameterLine(line3);
        CHECK(std::strcmp(iface.m_user_name, "bob smith") == 0);

        char line4[] = "method: POST\n";
        iface.CBugstarInterface::ParseParameterLine(line4);
        CHECK(std::strcmp(iface.m_method, "POST") == 0);

        char line5[] = "unknown_key: whatever\n";
        iface.CBugstarInterface::ParseParameterLine(line5);
        CHECK(std::strcmp(iface.m_target_ip, "192.168.0.1:80") == 0);
        CHECK(std::strcmp(iface.m_method, "POST") == 0);

        char line6[] = "user_name:\n";
        iface.CBugstarInterface::ParseParameterLine(line6);
        CHECK(std::strcmp(iface.m_user_name, "") == 0);
    }

    // CreateBug: field order owner / platform "1" / product "SA" /
    // XCoord / YCoord / ZCoord / grid / ScreenShot, sent as
    // MSG_BUG through SendMsg.
    {
        FakeNetwork net;
        net.connect_result = 9;
        TestInterface iface(&net);
        iface.m_port = 7777;
        std::strcpy(iface.m_target_ip, "10.0.0.1");
        char grid[] = "grid-42";
        char owner[] = "alice";
        unsigned char screen[] = {0x89, 'P', 'N', 'G', 0, 1, 2};
        iface.CreateBug(1.5f, -2.25f, 0.0f, grid, owner, screen,
                        sizeof(screen));
        CHECK(net.connect_calls == 1);
        CHECK(net.disconnect_calls == 1);
        // Frames: msg_id frame, then the bug message frame.
        unsigned int off = 0;
        unsigned int msg_id = MSG_BUG;
        CheckFrame(net, off, &msg_id, 4);
        CHECK(off + 4 <= net.sent_size);
        unsigned int msg_size = ReadU32(net.sent + off);
        const unsigned char* msg = net.sent + off + 4;
        CHECK(off + 4 + msg_size + 4 == net.sent_size);
        CHECK(ReadU32(msg + msg_size) == 0);

        unsigned int moff = 0;
        CheckStringField(msg, msg_size, moff, BUG_ASSIGNED_TO, "alice");
        CheckStringField(msg, msg_size, moff, BUG_REP_PLATFORM, "1");
        CheckStringField(msg, msg_size, moff, BUG_PRODUCT, "SA");
        CheckCustomField(msg, msg_size, moff, "XCoord", "text",
                         "1.500000", 8);
        CheckCustomField(msg, msg_size, moff, "YCoord", "text",
                         "-2.250000", 9);
        CheckCustomField(msg, msg_size, moff, "ZCoord", "text",
                         "0.000000", 8);
        CheckCustomField(msg, msg_size, moff, "grid", "text", "grid-42",
                         7);
        CheckCustomField(msg, msg_size, moff, "ScreenShot", "image",
                         screen, sizeof(screen));
        CHECK(moff == msg_size);
    }

    if (failures == 0)
        std::printf("test_bugstar_interface: all checks passed\n");
    return failures ? 1 : 0;
}
