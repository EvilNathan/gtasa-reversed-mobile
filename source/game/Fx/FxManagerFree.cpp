#include "FxManagerFree.h"

// FxManagerFree — see FxManagerFree.h. Reimplemented from
// the arm64 disassembly at 0x43D9F4..0x43DBA4 of the
// locked target. Status: reversed, NOT yet verified.
// No externals: both functions are self-contained.

void LogTestMatrix(const char*, const char*, int32) {}

namespace {

// NaN fails every >= / <= comparison, so it lands in the
// reset path exactly like the original's fcmp + b.lt on
// unordered operands (TERAMATI).
bool InRange(const RwV3d& v) {
    return v.x >= -70000.0f && v.x <= 70000.0f &&
           v.y >= -70000.0f && v.y <= 70000.0f &&
           v.z >= -70000.0f && v.z <= 70000.0f;
}

bool IsZero(const RwV3d& v) {
    return v.x == 0.0f && v.y == 0.0f && v.z == 0.0f;
}

} // namespace

void TestMatrix(RwMatrixTag* matrix) {
    if (!matrix) {
        return;
    }
    if (!InRange(matrix->right) || !InRange(matrix->up) ||
        !InRange(matrix->at) || !InRange(matrix->pos)) {
        matrix->right = {1.0f, 0.0f, 0.0f};
        matrix->up = {0.0f, 1.0f, 0.0f};
        matrix->at = {0.0f, 0.0f, 1.0f};
        matrix->pos = {0.0f, 0.0f, 0.0f};
        matrix->flags |= 0x20003;
        return;
    }
    if (IsZero(matrix->right)) {
        matrix->right = {1.0f, 0.0f, 0.0f};
    }
    if (IsZero(matrix->up)) {
        matrix->up = {0.0f, 1.0f, 0.0f};
    }
    if (IsZero(matrix->at)) {
        matrix->at = {0.0f, 0.0f, 1.0f};
    }
}
