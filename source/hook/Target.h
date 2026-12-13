#pragma once

#include <cstdint>

namespace gtarev {

// The locked target build. Offsets in the ledger are only valid for this
// exact libGTASA.so; see docs/TARGET.md. Refuse to hook anything else.
inline constexpr const char* kTargetLibName = "libGTASA.so";
inline constexpr const char* kTargetSha256Arm64 =
    "12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11";

// Base address of the loaded target library, 0 if not loaded yet.
// Implemented per-platform in TargetAndroid.cpp (phase 1); the host
// build returns 0 so tests never touch a real game process.
std::uintptr_t TargetBase();

// True only when the loaded target file hashes to the locked build.
// Android implementation in TargetAndroid.cpp; host stub returns false.
bool TargetMatchesLockedBuild();

// Resolves a ledger offset to a runtime address, or nullptr when the
// target is not loaded.
inline void* ResolveOffset(std::uintptr_t offsetArm64) {
    const std::uintptr_t base = TargetBase();
    if (base == 0) {
        return nullptr;
    }
    return reinterpret_cast<void*>(base + offsetArm64);
}

} // namespace gtarev
