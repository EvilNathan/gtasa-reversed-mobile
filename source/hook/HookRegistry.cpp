#include "HookRegistry.h"

namespace gtarev {

bool HookRegistry::Register(HookEntry entry) {
    if (entry.mangled.empty() || entry.replacement == nullptr) {
        return false;
    }
    for (const auto& existing : entries_) {
        if (existing.mangled == entry.mangled ||
            existing.offsetArm64 == entry.offsetArm64) {
            return false;
        }
    }
    entries_.push_back(std::move(entry));
    return true;
}

HookEntry* HookRegistry::Find(const std::string& mangled) {
    for (auto& entry : entries_) {
        if (entry.mangled == mangled) {
            return &entry;
        }
    }
    return nullptr;
}

bool HookRegistry::Enable(const std::string& mangled) {
    HookEntry* entry = Find(mangled);
    if (!entry) {
        return false;
    }
    if (entry->enabled) {
        return true;
    }
    if (!backend_.Install(*entry)) {
        return false;
    }
    entry->enabled = true;
    return true;
}

bool HookRegistry::Disable(const std::string& mangled) {
    HookEntry* entry = Find(mangled);
    if (!entry) {
        return false;
    }
    if (!entry->enabled) {
        return true;
    }
    if (!backend_.Remove(*entry)) {
        return false;
    }
    entry->enabled = false;
    return true;
}

std::size_t HookRegistry::EnableAll() {
    std::size_t enabled = 0;
    for (auto& entry : entries_) {
        if (Enable(entry.mangled)) {
            ++enabled;
        }
    }
    return enabled;
}

} // namespace gtarev
