#include "Target.h"

// Host stub: no game process exists in host tests.
namespace gtarev {
std::uintptr_t TargetBase() { return 0; }
bool TargetMatchesLockedBuild() { return false; }
} // namespace gtarev
