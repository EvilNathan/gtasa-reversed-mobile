// Host tests for CEntitySeekPosCalculatorVehicleId
// (source/game/Task/EntitySeekPosCalculatorVehicleId.cpp).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly at 0x6627D0, not device behaviour.
// No vptr asserts.
//
// Externals of the reversed TU: the base class (vtable /
// typeinfo keyed on the base ComputeEntitySeekPos) and
// CModelInfo::ms_modelInfoPtrs. Both are already reversed
// (Task/EntitySeekPosCalculator.cpp,
// ModelInfo/ModelInfo.cpp), so they are stubbed here as weak
// out-of-line definitions up front: standalone test links
// use these inert copies, and when the real TUs are linked
// too their strong definitions win. sinf/cosf are the real
// libm ones, as in the original. CPed/CEntity/CBaseModelInfo/
// CColModel are never constructed: the original reads only
// entity.m_transform (+0x08, heading +0x14), m_pMat (+0x18),
// m_nModelIndex (+0x32), modelInfo->m_pColModel (+0x30) and
// the box floats (+0x00/+0x04/+0x0C/+0x10), so raw storage
// laid out at those exact offsets is both sufficient and a
// check of the offsets.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "game/ModelInfo/ModelInfo.h" // CModelInfo (canonical)
#include "game/Task/EntitySeekPosCalculatorVehicleId.h"

__attribute__((weak)) void
CEntitySeekPosCalculator::ComputeEntitySeekPos(
    const CPed&, const CEntity&, CVector&) const {}

__attribute__((weak)) CBaseModelInfo*
    CModelInfo::ms_modelInfoPtrs[20000];

#define CHECK(x) assert(x)

namespace {

alignas(16) unsigned char g_pedStorage[256];
alignas(16) unsigned char g_entityStorage[256];
alignas(16) unsigned char g_matrixStorage[256];
alignas(16) unsigned char g_modelInfoStorage[256];
alignas(16) unsigned char g_colModelStorage[256];
alignas(16) unsigned char g_modelInfo2Storage[256];
alignas(16) unsigned char g_colModel2Storage[256];

const CPed& FakePed() {
    return reinterpret_cast<const CPed&>(g_pedStorage);
}
const CEntity& FakeEntity() {
    return reinterpret_cast<const CEntity&>(g_entityStorage);
}

void PutFloat(unsigned char* base, std::size_t off, float v) {
    std::memcpy(base + off, &v, sizeof(v));
}
void PutI16(unsigned char* base, std::size_t off, std::int16_t v) {
    std::memcpy(base + off, &v, sizeof(v));
}
void PutPtr(unsigned char* base, std::size_t off, const void* p) {
    std::memcpy(base + off, &p, sizeof(p));
}

void SetupBox(unsigned char* col, float minX, float minY,
              float maxX, float maxY) {
    // m_boxBound: m_vecMin +0x00, m_vecMax +0x0C. The z
    // faces are poisoned extremes: the original never reads
    // them, so they must not affect the result.
    PutFloat(col, 0x00, minX);
    PutFloat(col, 0x04, minY);
    PutFloat(col, 0x08, -999.0f); // min.z, unread
    PutFloat(col, 0x0C, maxX);
    PutFloat(col, 0x10, maxY);
    PutFloat(col, 0x14, 999.0f); // max.z, unread
}

// Matrix case: pos (10,20,30), xAxis (2,0,1), yAxis (0,3,-1)
// (deliberately non-unit: the original does not normalise),
// box min (-2,-4) max (6,8). Hence side = -2.5 (ids <= 2)
// or 6.5 (ids > 2); along = 4 (ids 0/3), -2 (ids 2/5),
// none (ids 1/4 and out of range).
void SetupMatrixEntity() {
    std::memset(g_pedStorage, 0xA5, sizeof(g_pedStorage));
    std::memset(g_entityStorage, 0x5A, sizeof(g_entityStorage));
    std::memset(g_matrixStorage, 0x3C, sizeof(g_matrixStorage));
    std::memset(g_modelInfoStorage, 0x11,
                sizeof(g_modelInfoStorage));
    std::memset(g_colModelStorage, 0x22,
                sizeof(g_colModelStorage));
    // Transform holds a different position/heading: with a
    // matrix allocated both must be ignored.
    PutFloat(g_entityStorage, 0x08, -100.0f);
    PutFloat(g_entityStorage, 0x0C, -100.0f);
    PutFloat(g_entityStorage, 0x10, -100.0f);
    PutFloat(g_entityStorage, 0x14, 1.25f); // heading
    PutPtr(g_entityStorage, 0x18, g_matrixStorage);
    PutI16(g_entityStorage, 0x32, 411); // m_nModelIndex
    // Matrix columns: x (xx/yx/zx) +0x00, y (xy/yy/zy) +0x10,
    // translation (tx/ty/tz) +0x30.
    PutFloat(g_matrixStorage, 0x00, 2.0f);
    PutFloat(g_matrixStorage, 0x04, 0.0f);
    PutFloat(g_matrixStorage, 0x08, 1.0f);
    PutFloat(g_matrixStorage, 0x10, 0.0f);
    PutFloat(g_matrixStorage, 0x14, 3.0f);
    PutFloat(g_matrixStorage, 0x18, -1.0f);
    PutFloat(g_matrixStorage, 0x30, 10.0f);
    PutFloat(g_matrixStorage, 0x34, 20.0f);
    PutFloat(g_matrixStorage, 0x38, 30.0f);
    PutPtr(g_modelInfoStorage, 0x30, g_colModelStorage);
    SetupBox(g_colModelStorage, -2.0f, -4.0f, 6.0f, 8.0f);
    CModelInfo::ms_modelInfoPtrs[411] =
        reinterpret_cast<CBaseModelInfo*>(g_modelInfoStorage);
}

void CheckOut(const CVector& out, float x, float y, float z) {
    CHECK(out.x == x && out.y == y && out.z == z);
}

CVector Seek(int32 posId) {
    CEntitySeekPosCalculatorVehicleId calc(posId);
    CVector out(999.0f, 999.0f, 999.0f);
    calc.ComputeEntitySeekPos(FakePed(), FakeEntity(), out);
    return out;
}

} // namespace

int main() {
    // Layout (also pinned by VALIDATE_SIZE/OFFSET in the
    // header): vptr + m_posId, sizeof 0x10.
    CHECK(sizeof(CEntitySeekPosCalculatorVehicleId) == 0x10);
    CHECK(alignof(CEntitySeekPosCalculatorVehicleId) ==
          alignof(void*));

    // Default ctor: m_posId 0 (TERAMATI in CreateTask).
    {
        CEntitySeekPosCalculatorVehicleId calc;
        CHECK(calc.m_posId == 0);
        CEntitySeekPosCalculatorVehicleId calc3(3);
        CHECK(calc3.m_posId == 3);
    }

    SetupMatrixEntity();

    // All six ids, exact binary arithmetic:
    // out = (10,20,30) + (2,0,1)*side + (0,3,-1)*along.
    CheckOut(Seek(0), 5.0f, 32.0f, 23.5f);  // side -2.5, along 4
    CheckOut(Seek(1), 5.0f, 20.0f, 27.5f);  // side -2.5, no along
    CheckOut(Seek(2), 5.0f, 14.0f, 29.5f);  // side -2.5, along -2
    CheckOut(Seek(3), 23.0f, 32.0f, 32.5f); // side 6.5, along 4
    CheckOut(Seek(4), 23.0f, 20.0f, 36.5f); // side 6.5, no along
    CheckOut(Seek(5), 23.0f, 14.0f, 38.5f); // side 6.5, along -2

    // Out-of-range ids are not clamped (quirk): negative ids
    // take the min.x side with no along term (like id 1),
    // ids >= 6 the max.x side with no along term (like id 4).
    CheckOut(Seek(-1), 5.0f, 20.0f, 27.5f);
    CheckOut(Seek(-100), 5.0f, 20.0f, 27.5f);
    CheckOut(Seek(6), 23.0f, 20.0f, 36.5f);
    CheckOut(Seek(100), 23.0f, 20.0f, 36.5f);

    // The model index really selects the box: point index
    // 412 at a second model with a zero box and seek there.
    {
        std::memset(g_modelInfo2Storage, 0x33,
                    sizeof(g_modelInfo2Storage));
        std::memset(g_colModel2Storage, 0x44,
                    sizeof(g_colModel2Storage));
        PutPtr(g_modelInfo2Storage, 0x30, g_colModel2Storage);
        SetupBox(g_colModel2Storage, 0.0f, 0.0f, 0.0f, 0.0f);
        CModelInfo::ms_modelInfoPtrs[412] =
            reinterpret_cast<CBaseModelInfo*>(
                g_modelInfo2Storage);
        PutI16(g_entityStorage, 0x32, 412);
        // side = 0 - 0.5, along = 0: (10,20,30)+(2,0,1)*-0.5
        CheckOut(Seek(0), 9.0f, 20.0f, 29.5f);
        PutI16(g_entityStorage, 0x32, 411);
        CheckOut(Seek(0), 5.0f, 32.0f, 23.5f);
    }

    // No matrix: pos/axes come from the simple transform.
    // Heading 0 => xAxis (1,0,0), yAxis (0,1,0).
    {
        SetupMatrixEntity();
        PutPtr(g_entityStorage, 0x18, nullptr);
        PutFloat(g_entityStorage, 0x08, 1.0f);
        PutFloat(g_entityStorage, 0x0C, 2.0f);
        PutFloat(g_entityStorage, 0x10, 3.0f);
        PutFloat(g_entityStorage, 0x14, 0.0f);
        CheckOut(Seek(0), -1.5f, 6.0f, 3.0f);
        CheckOut(Seek(1), -1.5f, 2.0f, 3.0f);
        CheckOut(Seek(5), 7.5f, 0.0f, 3.0f);
    }

    // Heading pi/2: xAxis ~(0,1,0), yAxis ~(-1,0,0).
    // id 1 (no along): pos + xAxis * -2.5 = (1, -0.5, 3).
    // id 0 (along 4):  pos + xAxis * -2.5 + yAxis * 4
    //                  = (-3, -0.5, 3).
    {
        PutFloat(g_entityStorage, 0x14, 1.57079632679f);
        const CVector out1 = Seek(1);
        CHECK(std::fabs(out1.x - 1.0f) < 1e-5f);
        CHECK(std::fabs(out1.y - -0.5f) < 1e-5f);
        CHECK(out1.z == 3.0f);
        const CVector out0 = Seek(0);
        CHECK(std::fabs(out0.x - -3.0f) < 1e-5f);
        CHECK(std::fabs(out0.y - -0.5f) < 1e-5f);
        CHECK(out0.z == 3.0f);
    }

    // Virtual dispatch through a base reference reaches this
    // override (single vtable slot), without asserting on
    // the vptr itself.
    {
        SetupMatrixEntity();
        CEntitySeekPosCalculatorVehicleId calc(3);
        const CEntitySeekPosCalculator& baseRef = calc;
        CVector out(0.0f, 0.0f, 0.0f);
        baseRef.ComputeEntitySeekPos(FakePed(), FakeEntity(),
                                     out);
        CheckOut(out, 23.0f, 32.0f, 32.5f);
    }

    std::printf(
        "test_entity_seek_pos_calculator_vehicle_id: OK\n");
    return 0;
}
