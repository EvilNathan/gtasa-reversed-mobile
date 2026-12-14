// Host tests for CNetworkPC. No device, no game process, no
// external stubs: the class is a self-contained stub backend.
#include <cstdio>
#include <cstring>

#include "../source/game/Network/NetworkPC.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

int main() {
    // BSS start state, then the only real state transition.
    CHECK(CNetworkPC::sm_network_up == false);
    CHECK(CNetworkPC::IsNetworkUp() == false);
    CNetworkPC::SetNetworkUp(true);
    CHECK(CNetworkPC::IsNetworkUp() == true);
    CHECK(CNetworkPC::sm_network_up == true);

    // Quirk: Init/Shutdown report success but never touch the flag.
    CNetworkPC::SetNetworkUp(false);
    CHECK(CNetworkPC::InitNetwork() == true);
    CHECK(CNetworkPC::IsNetworkUp() == false);
    CNetworkPC::SetNetworkUp(true);
    CHECK(CNetworkPC::ShutdownNetwork() == true);
    CHECK(CNetworkPC::IsNetworkUp() == true);

    // Quirk: constructing/destroying an instance leaves it alone.
    {
        CNetworkPC net;
        CHECK(CNetworkPC::IsNetworkUp() == true);
        CHECK(net._CheckError() == 0);

        // Constant-return stubs, arguments ignored, buffer intact.
        char host[] = "127.0.0.1";
        CHECK(net.Connect(7777, host) == 0);
        CHECK(net.Connect(0, nullptr) == 0);
        CHECK(net.Disconnect(0) == 1);
        CHECK(net.Disconnect(-1) == 1);
        char buf[8];
        std::memset(buf, 0x5A, sizeof(buf));
        CHECK(net.SendBytes(1, buf, sizeof(buf)) == 0);
        CHECK(net.RecvBytes(1, buf, sizeof(buf)) == 0);
        CHECK(net.SendBytes(0, nullptr, 0) == 0);
        CHECK(net.RecvBytes(0, nullptr, 0) == 0);
        for (char c : buf) CHECK(c == 0x5A);

        // Base subobject sits at offset 0 (only the vptr).
        CBugstarNetwork* base = &net;
        CHECK(static_cast<void*>(base) == static_cast<void*>(&net));

        // Virtual dispatch through the base hits the same stubs
        // (vtable slots 2..5).
        CHECK(base->Connect(1, host) == 0);
        CHECK(base->Disconnect(1) == 1);
        CHECK(base->SendBytes(1, buf, sizeof(buf)) == 0);
        CHECK(base->RecvBytes(1, buf, sizeof(buf)) == 0);
    }
    CHECK(CNetworkPC::IsNetworkUp() == true);

    // Deleting destructor (slot 1) through the base pointer.
    CBugstarNetwork* heap = new CNetworkPC;
    CHECK(heap->Disconnect(0) == 1);
    delete heap;
    CHECK(CNetworkPC::IsNetworkUp() == true);

    CNetworkPC::SetNetworkUp(false);
    if (failures == 0) std::printf("test_network_pc: all checks passed\n");
    return failures != 0;
}
