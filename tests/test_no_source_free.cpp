// Host tests for NoSourceFree (CRT trio + 27 displaced-
// instruction fragments). No device.
//
// Linking NoSourceFree.cpp interposes libc atexit in this
// executable (exact asm-label symbol); that is semantically
// identical forwarding to __cxa_atexit, and the tests below
// call the NoSourceFree:: aliases explicitly. Anything that
// would run the registered handlers (__on_dlclose / exit) is
// done in a forked child reporting through a pipe, so the
// parent test process is never finalized. The fragments are
// register-level load/store + branch-back in the original;
// on this host they are bare-ret shims under the exact
// symbols (see NoSourceFree.h), so here they are only checked
// callable, non-null and pairwise distinct. Their aarch64
// instruction bytes are checked against the original by
// disassembling the arm64 object, not by this host test.
#undef NDEBUG
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../source/game/Core/NoSourceFree.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

namespace {

int g_wrapper_calls = 0;
void* g_wrapper_arg = nullptr;
void WrapperProbe(void* arg) {
    ++g_wrapper_calls;
    g_wrapper_arg = arg;
}

int g_pipe_w = -1;
void PipeHandlerA() {
    const char c = 'A';
    (void)!write(g_pipe_w, &c, 1);
}
void PipeHandlerC() {
    const char c = 'C';
    (void)!write(g_pipe_w, &c, 1);
}

// Run child_fn in a forked child with a pipe; collect up to
// cap-1 bytes it writes and its exit status.
int RunChild(void (*child_fn)(), char* out, int cap) {
    int fds[2];
    if (pipe(fds) != 0)
        return -1;
    std::fflush(nullptr);
    const pid_t pid = fork();
    if (pid == 0) {
        close(fds[0]);
        g_pipe_w = fds[1];
        child_fn();
        _exit(42); // child_fn must _exit/exit itself
    }
    close(fds[1]);
    int n = 0;
    char buf[64];
    ssize_t r;
    while ((r = read(fds[0], buf, sizeof(buf))) > 0) {
        for (ssize_t i = 0; i < r && n < cap - 1; ++i)
            out[n++] = buf[i];
    }
    out[n] = '\0';
    close(fds[0]);
    int status = 0;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

// Register via our atexit, then __on_dlclose must run the
// handler immediately (before the 'B' marker), in the child.
void ChildFinalize() {
    const int rc = NoSourceFree::Atexit(&PipeHandlerA);
    const char r = rc == 0 ? '0' : '!';
    (void)!write(g_pipe_w, &r, 1);
    NoSourceFree::OnDlclose();
    const char c = 'B';
    (void)!write(g_pipe_w, &c, 1);
    _exit(0); // statics already finalized; do not run them again
}

// Register via our atexit, then plain exit() must run it.
void ChildExit() {
    if (NoSourceFree::Atexit(&PipeHandlerC) != 0)
        _exit(3);
    std::exit(0);
}

} // namespace

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    // __atexit_handler_wrapper: null is a no-op; non-null is
    // called with its own address in the first argument slot
    // (x0 quirk, TERAMATI).
    NoSourceFree::AtexitHandlerWrapper(nullptr);
    CHECK(g_wrapper_calls == 0);
    NoSourceFree::AtexitHandlerWrapper(
        reinterpret_cast<void (*)()>(&WrapperProbe));
    CHECK(g_wrapper_calls == 1);
    CHECK(g_wrapper_arg ==
          reinterpret_cast<void*>(&WrapperProbe));

    // atexit + __on_dlclose in a child: expect "0AB" (rc 0,
    // handler ran at finalize, then marker).
    char out[16];
    CHECK(RunChild(&ChildFinalize, out, sizeof(out)) == 0);
    CHECK(std::strcmp(out, "0AB") == 0);

    // atexit + exit() in a child: handler runs at exit.
    CHECK(RunChild(&ChildExit, out, sizeof(out)) == 0);
    CHECK(std::strcmp(out, "C") == 0);

    // 27 fragments: callable host shims, distinct addresses.
    void (*const frags[])() = {
        &NoSourceFree::Frag_0046_00000460_24,
        &NoSourceFree::Frag_00b4_00000ac6_6bf0,
        &NoSourceFree::Frag_00cc_00000e3e_194,
        &NoSourceFree::Frag_013b_0000203f_ef0,
        &NoSourceFree::Frag_013b_0000203f_1eec,
        &NoSourceFree::Frag_0142_000020ae_6858,
        &NoSourceFree::Frag_0142_000020ae_858,
        &NoSourceFree::Frag_0144_00002132_2e00,
        &NoSourceFree::Frag_014d_000021e8_2a6c,
        &NoSourceFree::Frag_014e_000022a9_3d18,
        &NoSourceFree::Frag_0154_00002367_3fc,
        &NoSourceFree::Frag_0163_000026ab_98,
        &NoSourceFree::Frag_0176_00002957_19a0,
        &NoSourceFree::Frag_01a1_00002c28_424,
        &NoSourceFree::Frag_01a7_00002c7d_8168,
        &NoSourceFree::Frag_01af_00002d10_299c,
        &NoSourceFree::Frag_01c1_00002e57_c94,
        &NoSourceFree::Frag_01de_00003046_5eec,
        &NoSourceFree::Frag_023d_000035ea_1464,
        &NoSourceFree::Frag_023d_000035ea_460,
        &NoSourceFree::Frag_0252_00003c34_3458,
        &NoSourceFree::Frag_0262_00004126_7860,
        &NoSourceFree::Frag_0262_00004126_8860,
        &NoSourceFree::Frag_027b_00004be1_6c10,
        &NoSourceFree::Frag_0286_00004d3f_18a0,
        &NoSourceFree::Frag_028d_00004ed8_6f78,
        &NoSourceFree::Frag_029f_00005073_3b10
    };
    constexpr int kFrags = sizeof(frags) / sizeof(frags[0]);
    static_assert(kFrags == 27, "27 e843419 fragments");
    for (int i = 0; i < kFrags; ++i) {
        CHECK(frags[i] != nullptr);
#if !defined(__aarch64__)
        frags[i](); // host bare-ret shim; aarch64 body needs
                    // live register state, never call it here
#endif
        for (int j = i + 1; j < kFrags; ++j)
            CHECK(frags[i] != frags[j]);
    }

    if (failures == 0)
        std::printf("test_no_source_free: all checks passed\n");
    return failures ? 1 : 0;
}
