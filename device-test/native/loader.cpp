// Runner: loads libGTASA.so (original) + libdtrev.so (reversed, rev_
// prefixed), forks one child per test case, collects JSON results.
#include <jni.h>
#include <android/log.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <ctime>
#include <cstring>
#include <string>
#include <vector>

#include "framework.h"
#include "cases.inc"   // generated: kCases[]
#include "ledger.inc"  // generated: kLedger[]

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "gtarevtest", __VA_ARGS__)

namespace {

void* g_orig = nullptr; // libGTASA.so handle
void* g_rev = nullptr;  // libdtrev.so handle
uintptr_t g_origBase = 0;

// Plain-name fallback (TERAMATI 2026-12-19, batch25
// timerand_diag_telemetry fail "global firstStartTime"):
// many globals are plain (extern "C"/asm label) in BOTH
// DSOs (firstStartTime, DailyUse, TheCamera, ...), but
// adapters name them by their would-be C++ mangling
// _Z<len><name>. Exact dlsym fails on both sides. When the
// name is exactly _Z<len><name> (no parameter suffix) and
// the exact symbol is absent, try the plain name (orig)
// / rev_<plain> (rev). Exact match always wins; a plain
// symbol that does not exist still fails closed.
const char* PlainOfMangled(const char* mangled, char* buf,
                           size_t bufSize) {
    if (mangled[0] != '_' || mangled[1] != 'Z') return nullptr;
    const char* p = mangled + 2;
    if (*p < '0' || *p > '9') return nullptr;
    long len = 0;
    while (*p >= '0' && *p <= '9') len = len * 10 + (*p++ - '0');
    if (len <= 0 || (long)std::strlen(p) != len ||
        (size_t)len + 1 > bufSize)
        return nullptr;
    std::memcpy(buf, p, (size_t)len + 1);
    return buf;
}

void* OrigSym(const char* mangled) {
    if (void* p = dlsym(g_orig, mangled)) return p;
    char plain[128];
    if (PlainOfMangled(mangled, plain, sizeof plain))
        if (void* p = dlsym(g_orig, plain)) return p;
    // TU-static (_ZL...) and other locals are absent from .dynsym but
    // present in .symtab at exactly the ledger address (verified
    // offline 2026-12-18: all 440 _ZL ledger rows match symtab, first
    // LOAD segment has vaddr 0, so base+addr is the function).
    // Fail closed when the mangled name maps to several ledger rows
    // at different addresses (3 jpeg _ZL names x2, __cxx_global_array
    // _dtor family): first-match would silently A/B the wrong TU body.
    // Those rows must use OrigSymAt() with their ledger address.
    unsigned addr = 0;
    bool found = false;
    for (const auto& e : kLedger) {
        if (std::strcmp(e.mangled, mangled) != 0) continue;
        if (found && e.addr != addr) return nullptr; // ambiguous name
        found = true;
        addr = e.addr;
    }
    if (found && g_origBase)
        return reinterpret_cast<void*>(g_origBase + addr);
    return nullptr;
}
// Original function by ledger address (duplicate-name rows). The
// address must be a ledger row address -- never a guessed offset.
void* OrigSymAt(unsigned addr) {
    if (!g_origBase) return nullptr;
    for (const auto& e : kLedger)
        if (e.addr == addr)
            return reinterpret_cast<void*>(g_origBase + addr);
    return nullptr;
}
void* RevSym(const char* mangled) {
    std::string name = std::string("rev_") + mangled;
    if (void* p = dlsym(g_rev, name.c_str())) return p;
    char plain[128];
    if (PlainOfMangled(mangled, plain, sizeof plain)) {
        std::string plainName = std::string("rev_") + plain;
        return dlsym(g_rev, plainName.c_str());
    }
    return nullptr;
}
// Reversed function by full exported name ("rev_..." as in libdtrev.so
// dynsym). For duplicate-name rows whose rev body lives under a
// different mangling (anon-namespace / named-namespace copy); see
// proposals/ZL-ALIAS.md for the jpeg mapping table.
void* RevSymNamed(const char* revName) {
    if (std::strncmp(revName, "rev_", 4) != 0) return nullptr;
    return dlsym(g_rev, revName);
}

std::string JsonEscape(const char* s) {
    std::string out;
    for (; *s; ++s) {
        if (*s == '"' || *s == '\\') { out += '\\'; out += *s; }
        else if ((unsigned char)*s < 0x20) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", *s); out += b; }
        else out += *s;
    }
    return out;
}

struct Result {
    std::string json;
    int status = 0; // 0 pass, 1 fail, 2 crash, 3 timeout
    long long elapsedMs = 0;
    // Child could not be reaped within the bounded reap window
    // after SIGKILL (D-state): caller must fail fast (emit +
    // _exit) instead of forking on top of a leaked child.
    bool unreaped = false;
};

long long NowMs() {
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

// Runs fn in a forked child; child writes one JSON object to the pipe.
// Hang hardening (proposals/batch34/hang-timeout.md §4.1): the
// deadline is wall-clock (CLOCK_MONOTONIC), pipe draining is
// bounded per iteration and in total (a rogue writer inheriting
// the pipe fd cannot starve the deadline or grow memory without
// bound), the child gets its own session + PDEATHSIG so the
// whole process group can be SIGKILLed, and the reap after
// SIGKILL is bounded -- a D-state child used to hang the parent
// forever in a blocking waitpid. onChild(pid) runs in the parent
// right after fork (progress.txt pid/since for the runner).
template <typename F, typename OnChild>
Result RunForked(int timeoutSec, F&& fn, OnChild&& onChild) {
    constexpr size_t kMaxData = 1u << 20; // 1 MiB payload cap
    int pipefd[2];
    if (pipe(pipefd) != 0) return {"{\"error\":\"pipe\"}", 2, 0, false};
    const pid_t parentPid = getpid();
    const long long startMs = NowMs();
    const long long deadlineMs = startMs + (long long)timeoutSec * 1000;
    pid_t pid = fork();
    if (pid == 0) {
        close(pipefd[0]);
        setsid();
        prctl(PR_SET_PDEATHSIG, SIGKILL);
        if (getppid() != parentPid) _exit(127); // parent already gone
        std::string out = fn();
        const char* p = out.data();
        size_t left = out.size();
        while (left) {
            ssize_t w = write(pipefd[1], p, left);
            if (w <= 0) break;
            p += w; left -= (size_t)w;
        }
        close(pipefd[1]);
        _exit(0);
    }
    if (pid < 0) {
        close(pipefd[0]);
        close(pipefd[1]);
        return {"{\"error\":\"fork\"}", 2, NowMs() - startMs, false};
    }
    onChild(pid);
    close(pipefd[1]);
    fcntl(pipefd[0], F_SETFL, O_NONBLOCK);
    std::string data;
    bool truncated = false;
    auto drain = [&] {
        char buf[8192];
        for (int i = 0; i < 16; ++i) { // bounded per iteration
            ssize_t r = read(pipefd[0], buf, sizeof buf);
            if (r <= 0) break;
            if (data.size() < kMaxData) {
                size_t take = kMaxData - data.size();
                if ((size_t)r > take) truncated = true;
                data.append(buf, (size_t)r < take ? (size_t)r : take);
            } else {
                truncated = true; // keep draining, discard
            }
        }
    };
    int status = 0;
    bool done = false, timedOut = false, unreaped = false;
    while (!done) {
        drain();
        pid_t w = waitpid(pid, &status, WNOHANG);
        if (w == pid) {
            done = true;
        } else if (w < 0 && errno == ECHILD) {
            done = true; // nothing left to wait for; payload decides
        } else if (NowMs() >= deadlineMs) {
            timedOut = true;
            if (kill(-pid, SIGKILL) != 0) kill(pid, SIGKILL);
            // Bounded reap (5 s): SIGKILL stays pending while the
            // child is in uninterruptible sleep (D-state).
            const long long reapDeadlineMs = NowMs() + 5000;
            for (;;) {
                drain();
                w = waitpid(pid, &status, WNOHANG);
                if (w == pid || (w < 0 && errno == ECHILD)) break;
                if (NowMs() >= reapDeadlineMs) {
                    unreaped = true;
                    break;
                }
                usleep(50 * 1000);
            }
            done = true;
        } else {
            usleep(50 * 1000);
        }
    }
    drain();
    close(pipefd[0]);
    const long long elapsedMs = NowMs() - startMs;
    if (timedOut) {
        if (unreaped)
            data = "{\"timeout\":\"dstate-unreaped\"}";
        else if (data.empty() || truncated) {
            char b[64];
            std::snprintf(b, sizeof b, "{\"timeout\":\"%ds\"}",
                          timeoutSec);
            data = b;
        }
        return {data, 3, elapsedMs, unreaped};
    }
    if (truncated) data = "{\"error\":\"output-truncated\"}";
    if (WIFSIGNALED(status)) {
        char b[64];
        std::snprintf(b, sizeof b, "signal %d", WTERMSIG(status));
        if (data.empty()) data = std::string("{\"crash\":\"") + b + "\"}";
        return {data, 2, elapsedMs, false};
    }
    return {data, -1, elapsedMs, false}; // caller decides pass/fail
}

std::string StructuralJson() {
    long origFound = 0, revFound = 0, both = 0;
    std::string missing;
    int missingShown = 0;
    for (const auto& e : kLedger) {
        // OrigSym falls back to base+ledger-addr: original locals
        // (static/hidden) are not in dynsym but exist in symtab at
        // exactly that address (verified offline 2026-12-17).
        bool o = OrigSym(e.mangled) != nullptr;
        bool r = RevSym(e.mangled) != nullptr;
        origFound += o; revFound += r; both += (o && r);
        if ((!o || !r) && missingShown < 2000) {
            if (missingShown++) missing += ",";
            missing += "{\"mangled\":\"" + JsonEscape(e.mangled) +
                       "\",\"subsystem\":\"" + JsonEscape(e.subsystem) +
                       "\",\"orig\":" + (o ? "true" : "false") +
                       ",\"rev\":" + (r ? "true" : "false") + "}";
        }
    }
    char head[512];
    long totalN = (long)(sizeof(kLedger) / sizeof(kLedger[0]));
    std::snprintf(head, sizeof head,
                  "{\"checks\":%ld,\"failures\":%ld,\"total\":%ld,\"origFound\":%ld,\"revFound\":%ld,\"both\":%ld,\"missing\":[",
                  totalN, totalN - both, totalN, origFound, revFound, both);
    return std::string(head) + missing + "]}";
}

} // namespace

extern "C" JNIEXPORT jstring JNICALL
Java_com_evilnathan_gtasareversed_test_MainActivity_nativeRun(
    JNIEnv* env, jobject, jstring outDirJ, jstring libDirJ, jstring filterJ) {
    auto get = [&](jstring s) {
        const char* c = env->GetStringUTFChars(s, nullptr);
        std::string r = c ? c : "";
        env->ReleaseStringUTFChars(s, c);
        return r;
    };
    std::string outDir = get(outDirJ), libDir = get(libDirJ), filter = get(filterJ);
    std::string resultsPath = outDir + "/results.jsonl";
    std::string progressPath = outDir + "/progress.txt";
    FILE* results = std::fopen(resultsPath.c_str(), "w");

    auto emit = [&](const std::string& line) {
        if (results) { std::fputs(line.c_str(), results); std::fputc('\n', results); std::fflush(results); }
        LOG("%s", line.c_str());
    };

    std::string gtasaPath = libDir + "/libGTASA.so";
    std::string dtrevPath = libDir + "/libdtrev.so";
    dlerror();
    g_orig = dlopen(gtasaPath.c_str(), RTLD_NOW | RTLD_GLOBAL);
    if (!g_orig) {
        emit("{\"fatal\":\"dlopen libGTASA.so: " + JsonEscape(dlerror()) + "\"}");
        if (results) std::fclose(results);
        return env->NewStringUTF("FATAL dlopen libGTASA.so (see results.jsonl)");
    }
    Dl_info info{};
    if (dladdr(dlsym(g_orig, "_ZN7CVector9NormaliseEv"), &info))
        g_origBase = reinterpret_cast<uintptr_t>(info.dli_fbase);
    dlerror();
    g_rev = dlopen(dtrevPath.c_str(), RTLD_LAZY | RTLD_LOCAL);
    if (!g_rev) {
        emit("{\"fatal\":\"dlopen libdtrev.so: " + JsonEscape(dlerror()) + "\"}");
        if (results) std::fclose(results);
        return env->NewStringUTF("FATAL dlopen libdtrev.so (see results.jsonl)");
    }
    emit("{\"loaded\":true,\"origBase\":\"" + std::to_string(g_origBase) + "\"}");

    int pass = 0, fail = 0, crash = 0, timeout = 0, total = 0;
    long checks = 0, failures = 0;

    auto runOne = [&](const std::string& group, const std::string& name,
                      const std::string& symsJson, int timeoutSec, auto&& body) {
        ++total;
        auto writeProgress = [&](pid_t childPid) {
            if (FILE* pf = std::fopen(progressPath.c_str(), "w")) {
                std::fprintf(pf, "%d cases done, running %s/%s pid=%d since=%lld\npass=%d fail=%d crash=%d timeout=%d\n",
                             total - 1, group.c_str(), name.c_str(),
                             (int)childPid, (long long)std::time(nullptr),
                             pass, fail, crash, timeout);
                std::fclose(pf);
            }
        };
        writeProgress(0);
        Result r = RunForked(timeoutSec, body,
                             [&](pid_t childPid) { writeProgress(childPid); });
        std::string status;
        if (r.status == 2) { status = "crash"; ++crash; }
        else if (r.status == 3) { status = "timeout"; ++timeout; }
        else {
            // payload contains "failures":N
            long f = 0, ch = 0;
            const char* fp = std::strstr(r.json.c_str(), "\"failures\":");
            const char* cp = std::strstr(r.json.c_str(), "\"checks\":");
            if (fp) f = std::strtol(fp + 11, nullptr, 10);
            if (cp) ch = std::strtol(cp + 9, nullptr, 10);
            checks += ch; failures += f;
            if (f == 0 && ch > 0) { status = "pass"; ++pass; }
            else { status = "fail"; ++fail; }
        }
        emit("{\"group\":\"" + JsonEscape(group.c_str()) + "\",\"case\":\"" +
             JsonEscape(name.c_str()) + "\",\"status\":\"" + status +
             "\",\"elapsedMs\":" + std::to_string(r.elapsedMs) +
             ",\"symbols\":" + symsJson + ",\"detail\":" +
             (r.json.empty() ? "{}" : r.json) + "}");
        if (r.unreaped) {
            // Fail fast (hang-timeout.md §4.1.4): the child is
            // stuck in D-state and cannot be reaped; do not fork
            // further cases on top of it. Emit a partial summary
            // so the runner pulls results and force-stop/starts
            // the next group from a clean process.
            char summary[512];
            std::snprintf(summary, sizeof summary,
                          "DONE cases=%d pass=%d fail=%d crash=%d timeout=%d checks=%ld failures=%ld",
                          total, pass, fail, crash, timeout, checks, failures);
            emit(std::string("{\"summary\":\"") + summary +
                 "\",\"partial\":\"dstate-unreaped\"}");
            if (FILE* pf = std::fopen(progressPath.c_str(), "w")) {
                std::fprintf(pf, "%s\n", summary);
                std::fclose(pf);
            }
            if (results) std::fflush(results);
            _exit(3);
        }
    };

    if (filter.empty() || filter == "structural") {
        runOne("structural", "ledger_symbols", "[]", 120, [] {
            return StructuralJson();
        });
    }

    for (const auto& cs : kCases) {
        if (!filter.empty() && filter != cs.group && filter != cs.name) continue;
        std::string syms = "[";
        for (int i = 0; i < cs.nsyms; ++i) {
            if (i) syms += ",";
            syms += "\"" + JsonEscape(cs.syms[i]) + "\"";
        }
        syms += "]";
        std::string fnName = std::string("dtcase_") + cs.name;
        // Per-case timeout 10 s (was 25; hang-timeout.md §4.3.1).
        // Data check, run 2026-12-19-58cd5be run-log.tsv (no
        // per-case timing in that run; elapsedMs above now
        // records it): 267/301 groups finished in 9-10 s total
        // including ~4-5 s startup + 5 s runner poll, and the 12
        // groups whose residual (duration - 25 s x timeouts)
        // exceeds 19 s are all many-case groups averaging
        // <=0.76 s/case (worst: globalctor 110 s/145 cases) --
        // no legitimately slow pass case anywhere near 10 s.
        // Structural keeps its 120 s above. If elapsedMs ever
        // shows a real case approaching 10 s, give that case an
        // explicit override instead of raising this for all.
        runOne(cs.group, cs.name, syms, 10, [&] {
            auto fn = reinterpret_cast<void (*)(dt::Ctx&)>(dlsym(g_rev, fnName.c_str()));
            if (!fn) return std::string("{\"checks\":0,\"failures\":1,\"firstFail\":\"case symbol missing\"}");
            dt::Ctx c;
            c.origFn = OrigSym;
            c.revFn = RevSym;
            c.origAtFn = OrigSymAt;
            c.revNamedFn = RevSymNamed;
            fn(c);
            char buf[1024];
            std::snprintf(buf, sizeof buf, "{\"checks\":%d,\"failures\":%d,\"nearMisses\":%d,\"firstFail\":\"%s\"}",
                          c.checks, c.failures, c.nearMisses, JsonEscape(c.firstFail).c_str());
            return std::string(buf);
        });
    }

    char summary[512];
    std::snprintf(summary, sizeof summary,
                  "DONE cases=%d pass=%d fail=%d crash=%d timeout=%d checks=%ld failures=%ld",
                  total, pass, fail, crash, timeout, checks, failures);
    emit(std::string("{\"summary\":\"") + summary + "\"}");
    if (FILE* pf = std::fopen(progressPath.c_str(), "w")) {
        std::fprintf(pf, "%s\n", summary);
        std::fclose(pf);
    }
    if (results) std::fclose(results);
    return env->NewStringUTF(summary);
}
