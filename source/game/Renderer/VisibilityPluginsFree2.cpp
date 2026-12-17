// VisibilityPluginsFree2 — RwStuff/VisibilityPlugins.cpp
// file-static callbacks, see VisibilityPluginsFree2.h.
// Status: reversed, NOT verified on device.
#include "VisibilityPluginsFree2.h"

#include <cstdint>

namespace {
VisibilityPluginsFree2AtomicInfo* AtomicInfo(RpAtomic* atomic) {
    return reinterpret_cast<VisibilityPluginsFree2AtomicInfo*>(
        reinterpret_cast<char*>(atomic) +
        CVisibilityPlugins::ms_atomicPluginOffset);
}
} // namespace

// 0x6F9CF8 (VisibilityPlugins.cpp:678). Static exactly as in
// the original, so the symbol is
// _ZL27setClumpForAllAtomicsFlagCBP8RpAtomicPv. The
// used attribute keeps the symbol in this TU, where no
// caller references it (the original caller is
// SetClumpForAllAtomicsFlag in VisibilityPlugins.cpp).
__attribute__((used)) static RpAtomic* setClumpForAllAtomicsFlagCB(RpAtomic* atomic,
                                             void* data) {
    VisibilityPluginsFree2AtomicInfo* info = AtomicInfo(atomic);
    info->id = static_cast<uint16>(
        info->id |
        static_cast<uint16>(reinterpret_cast<std::uintptr_t>(data)));
    return atomic;
}

// 0x6F9D48 (VisibilityPlugins.cpp:702). Symbol
// _ZL29clearClumpForAllAtomicsFlagCBP8RpAtomicPv.
__attribute__((used)) static RpAtomic* clearClumpForAllAtomicsFlagCB(RpAtomic* atomic,
                                               void* data) {
    VisibilityPluginsFree2AtomicInfo* info = AtomicInfo(atomic);
    info->id = static_cast<uint16>(
        info->id &
        ~static_cast<uint16>(reinterpret_cast<std::uintptr_t>(data)));
    return atomic;
}
