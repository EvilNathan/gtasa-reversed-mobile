#pragma once

#include <cstddef>
#include <cstdint>

// Fixed-width aliases matching the original codebase's naming style.
using int8 = std::int8_t;
using uint8 = std::uint8_t;
using int16 = std::int16_t;
using uint16 = std::uint16_t;
using int32 = std::int32_t;
using uint32 = std::uint32_t;
using int64 = std::int64_t;
using uint64 = std::uint64_t;

// Compile-time layout checks. Every reversed class that mirrors an
// original struct must pin its size (and key member offsets) with these,
// for both ABIs once the x32 target is added.
#define VALIDATE_SIZE(cls, size) \
    static_assert(sizeof(cls) == (size), "sizeof(" #cls ") mismatch")
#define VALIDATE_OFFSET(cls, member, offset) \
    static_assert(offsetof(cls, member) == (offset), \
                  "offsetof(" #cls "::" #member ") mismatch")
