#include "InlineHookArm64.h"

#if defined(__ANDROID__) && defined(__aarch64__)

#include <cstring>
#include <map>
#include <sys/mman.h>
#include <unistd.h>

#include "Target.h"

namespace gtarev {
namespace {

constexpr std::size_t kPatchSize = 16;

struct Installed {
    void* target;
    std::uint8_t saved[kPatchSize];
    void* trampoline; // mmap'd, kPatchSize + 16 bytes
};

std::map<std::string, Installed> g_installed;

bool Patch(void* addr, const void* bytes, std::size_t size) {
    const long page = sysconf(_SC_PAGESIZE);
    auto start = reinterpret_cast<std::uintptr_t>(addr) & ~(page - 1);
    auto end = (reinterpret_cast<std::uintptr_t>(addr) + size + page - 1) & ~(page - 1);
    if (mprotect(reinterpret_cast<void*>(start), end - start,
                 PROT_READ | PROT_WRITE) != 0) {
        return false;
    }
    std::memcpy(addr, bytes, size);
    __builtin___clear_cache(static_cast<char*>(addr),
                            static_cast<char*>(addr) + size);
    return mprotect(reinterpret_cast<void*>(start), end - start,
                    PROT_READ | PROT_EXEC) == 0;
}

} // namespace

bool InlineHookBackendArm64::Install(HookEntry& entry) {
    void* target = ResolveOffset(entry.offsetArm64);
    if (!target || g_installed.count(entry.mangled)) {
        return false;
    }
    std::uint32_t head[4];
    std::memcpy(head, target, kPatchSize);
    for (std::uint32_t insn : head) {
        if (IsPcRelativeArm64(insn)) {
            return false; // see shortcut note in the header
        }
    }

    // Trampoline: saved head + absolute jump back to target+16.
    void* tramp = mmap(nullptr, kPatchSize + 16, PROT_READ | PROT_WRITE,
                       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (tramp == MAP_FAILED) {
        return false;
    }
    std::memcpy(tramp, head, kPatchSize);
    std::uint32_t jumpBack[4];
    EncodeAbsoluteJumpArm64(
        jumpBack, reinterpret_cast<std::uintptr_t>(target) + kPatchSize);
    std::memcpy(static_cast<char*>(tramp) + kPatchSize, jumpBack, 16);
    __builtin___clear_cache(static_cast<char*>(tramp),
                            static_cast<char*>(tramp) + kPatchSize + 16);
    if (mprotect(tramp, kPatchSize + 16, PROT_READ | PROT_EXEC) != 0) {
        munmap(tramp, kPatchSize + 16);
        return false;
    }

    std::uint32_t patch[4];
    EncodeAbsoluteJumpArm64(
        patch, reinterpret_cast<std::uintptr_t>(entry.replacement));
    if (!Patch(target, patch, kPatchSize)) {
        munmap(tramp, kPatchSize + 16);
        return false;
    }

    Installed installed{target, {}, tramp};
    std::memcpy(installed.saved, head, kPatchSize);
    g_installed[entry.mangled] = installed;
    if (entry.original) {
        *entry.original = tramp;
    }
    return true;
}

bool InlineHookBackendArm64::Remove(HookEntry& entry) {
    auto it = g_installed.find(entry.mangled);
    if (it == g_installed.end()) {
        return false;
    }
    if (!Patch(it->second.target, it->second.saved, kPatchSize)) {
        return false;
    }
    munmap(it->second.trampoline, kPatchSize + 16);
    g_installed.erase(it);
    return true;
}

} // namespace gtarev

#else // host / non-arm64: backend exists but refuses, registry logic stays testable

namespace gtarev {
bool InlineHookBackendArm64::Install(HookEntry&) { return false; }
bool InlineHookBackendArm64::Remove(HookEntry&) { return false; }
} // namespace gtarev

#endif
