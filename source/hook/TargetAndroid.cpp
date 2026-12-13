#include "Target.h"

#if defined(__ANDROID__)

#include <cstring>
#include <link.h>
#include <string>

#include "Sha256.h"

namespace gtarev {
namespace {

struct Found {
    std::uintptr_t base = 0;
    std::string path;
};

int Callback(struct dl_phdr_info* info, std::size_t, void* data) {
    auto* found = static_cast<Found*>(data);
    const char* name = info->dlpi_name;
    if (!name || !std::strstr(name, kTargetLibName)) {
        return 0;
    }
    found->base = info->dlpi_addr;
    found->path = name;
    return 1;
}

Found FindTarget() {
    Found found;
    dl_iterate_phdr(Callback, &found);
    return found;
}

} // namespace

std::uintptr_t TargetBase() {
    return FindTarget().base;
}

// True only when the loaded libGTASA.so file hashes to the locked build.
// Hook installation must check this first (docs/TARGET.md).
bool TargetMatchesLockedBuild() {
    const Found found = FindTarget();
    if (found.base == 0 || found.path.empty()) {
        return false;
    }
    return Sha256FileHex(found.path.c_str()) == kTargetSha256Arm64;
}

} // namespace gtarev

#endif
