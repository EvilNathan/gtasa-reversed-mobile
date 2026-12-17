// Host tests for emu_CustomShaderSet / emu_CustomShaderUniform
// (EmuShaderTemplate, reversed, not device-verified).
// Build: g++ -std=c++17 -O2 tests/test_emu_shader_template.cpp
//            source/game/Renderer/EmuShaderTemplate.cpp
// The three globals get strong fakes with the original names
// here (curAssignedShader is defined in ImplShader.cpp in the
// library; weak inert stubs also exist in collision_stubs.cpp).
// No libc/libm/std::/new/delete/vtable/typeinfo stubs: the
// fake RQShader's vtable is the real C++ one, as in the
// original. EmuShader objects are raw storage with only the
// `shader` member set — its ctor/dtor are not under test.
#undef NDEBUG
#include "../source/game/Renderer/EmuShaderTemplate.h"
#include "../source/game/Renderer/ImplShader.h"

#include <cstdint>
#include <cstdio>

// ---- strong fakes for the globals ---------------------------
EmuShader* EmuShader::curCustomShader;
RQShader* EmuShader::curSelectedShader;
EmuShader* curAssignedShader;
bool ShaderClosetInitialized; // ImplShader.h extern, unused here

namespace {

struct FakeRQShader : RQShader {
    int setVectorCalls = 0;
    RQShaderVectorConstantID lastId = SCV_MAX;
    const float* lastData = nullptr;
    int32 lastNumVals = 0;

    void SetVectorConstant(RQShaderVectorConstantID id,
                           const float* data,
                           int32 numVals) override {
        setVectorCalls++;
        lastId = id;
        lastData = data;
        lastNumVals = numVals;
    }
    void SetMatrixConstant(RQShaderMatrixConstantID,
                           const float*) override {}
    void SetBonesConstant(int32, const float*) override {}
    void SetColorAttribute(const float*) override {}
    void Select() override {}
};

// Raw EmuShader storage; only member `shader` (+0x00) is read
// by the functions under test.
struct RawEmuShader {
    alignas(EmuShader) unsigned char bytes[sizeof(EmuShader)];
    EmuShader* get() {
        return reinterpret_cast<EmuShader*>(bytes);
    }
    void setInner(RQShader* inner) { get()->shader = inner; }
};

int failures;

} // namespace

#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

int main() {
    FakeRQShader innerA, innerB;
    RawEmuShader rawA, rawB, rawNull;
    rawA.setInner(&innerA);
    rawB.setInner(&innerB);
    rawNull.setInner(nullptr);
    EmuShader* emuA = rawA.get();
    EmuShader* emuB = rawB.get();
    EmuShader* sentinel =
        reinterpret_cast<EmuShader*>(std::uintptr_t(0x12340));

    // ---- Set(non-null): all three globals -------------------
    EmuShader::curCustomShader = nullptr;
    EmuShader::curSelectedShader = nullptr;
    curAssignedShader = sentinel;
    emu_CustomShaderSet(emuA);
    CHECK(EmuShader::curCustomShader == emuA);
    CHECK(curAssignedShader == nullptr);
    CHECK(EmuShader::curSelectedShader ==
          static_cast<RQShader*>(&innerA));

    // Set(other) overwrites custom + selected, re-clears
    // assigned.
    curAssignedShader = sentinel;
    emu_CustomShaderSet(emuB);
    CHECK(EmuShader::curCustomShader == emuB);
    CHECK(curAssignedShader == nullptr);
    CHECK(EmuShader::curSelectedShader ==
          static_cast<RQShader*>(&innerB));

    // ---- Set(nullptr): selected stays stale (quirk) ---------
    curAssignedShader = sentinel;
    emu_CustomShaderSet(nullptr);
    CHECK(EmuShader::curCustomShader == nullptr);
    CHECK(curAssignedShader == nullptr);
    CHECK(EmuShader::curSelectedShader ==
          static_cast<RQShader*>(&innerB)); // untouched

    // ---- Set(emu with null inner): selected becomes null ----
    curAssignedShader = sentinel;
    emu_CustomShaderSet(rawNull.get());
    CHECK(EmuShader::curCustomShader == rawNull.get());
    CHECK(curAssignedShader == nullptr);
    CHECK(EmuShader::curSelectedShader == nullptr);

    // ---- Uniform: forwards to inner SetVectorConstant -------
    // Argument order (shader, id, numVals, data) must arrive as
    // (id, data, numVals): distinct id/numVals and a data
    // pointer identity check prove the swap.
    float data[4] = {1.0f, 2.0f, 3.0f, 4.0f};
    emu_CustomShaderUniform(emuA, 20, 4, data);
    CHECK(innerA.setVectorCalls == 1);
    CHECK(innerA.lastId == SCV_RedGrade); // 20
    CHECK(innerA.lastData == data);
    CHECK(innerA.lastNumVals == 4);
    CHECK(innerB.setVectorCalls == 0); // routed via emuA only
    CHECK(data[0] == 1.0f && data[3] == 4.0f); // untouched

    emu_CustomShaderUniform(emuB, 15, 3, data);
    CHECK(innerB.setVectorCalls == 1);
    CHECK(innerB.lastId == SCV_ContrastMult); // 15
    CHECK(innerB.lastData == data);
    CHECK(innerB.lastNumVals == 3);
    CHECK(innerA.setVectorCalls == 1);

    // Bit-for-bit forwarding: id 0xFFFFFFFF and a negative
    // numVals pass through unclamped; null data is forwarded
    // as-is (the fake does not dereference it).
    emu_CustomShaderUniform(emuA, 0xFFFFFFFFu, -1, nullptr);
    CHECK(innerA.setVectorCalls == 2);
    CHECK(static_cast<uint32>(innerA.lastId) == 0xFFFFFFFFu);
    CHECK(innerA.lastData == nullptr);
    CHECK(innerA.lastNumVals == -1);

    // Uniform does not touch the selection globals.
    EmuShader::curCustomShader = emuB;
    EmuShader::curSelectedShader = &innerB;
    curAssignedShader = sentinel;
    emu_CustomShaderUniform(emuA, 0, 1, data);
    CHECK(innerA.setVectorCalls == 3);
    CHECK(innerA.lastId == SCV_AmbientLightColor); // 0
    CHECK(EmuShader::curCustomShader == emuB);
    CHECK(EmuShader::curSelectedShader ==
          static_cast<RQShader*>(&innerB));
    CHECK(curAssignedShader == sentinel);

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
