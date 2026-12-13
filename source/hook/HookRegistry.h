#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace gtarev {

// One reversed function that can replace the original in libGTASA.so.
//
// `mangled` is the ledger key (ledger/functions-arm64.csv). `offsetArm64`
// is the function offset inside the locked target build (docs/TARGET.md);
// it must match the ledger address. `replacement` is our reimplementation,
// `original` receives a callable pointer to the original implementation
// when the hook is installed (for A/B comparison and fallbacks).
struct HookEntry {
    std::string mangled;
    std::uintptr_t offsetArm64 = 0;
    void* replacement = nullptr;
    void** original = nullptr;
    bool enabled = false;
};

// Backend that actually patches code. The Android backend (inline hook)
// lands in phase 1; host tests use a fake backend. Keeping this behind an
// interface means the registry logic is testable without a device.
struct IHookBackend {
    virtual ~IHookBackend() = default;
    virtual bool Install(HookEntry& entry) = 0;
    virtual bool Remove(HookEntry& entry) = 0;
};

// Single door for every replacement, mirroring gta-reversed's hook macros
// but with per-function toggles so each reversed function can be A/B
// tested against the original on device before it is marked verified.
class HookRegistry {
public:
    explicit HookRegistry(IHookBackend& backend) : backend_(backend) {}

    // Registers an entry. Returns false on duplicate mangled name or
    // duplicate offset (both would make the ledger ambiguous).
    bool Register(HookEntry entry);

    bool Enable(const std::string& mangled);
    bool Disable(const std::string& mangled);

    // Enables every registered entry; returns how many succeeded.
    std::size_t EnableAll();

    const std::vector<HookEntry>& Entries() const { return entries_; }
    HookEntry* Find(const std::string& mangled);

private:
    IHookBackend& backend_;
    std::vector<HookEntry> entries_;
};

} // namespace gtarev
