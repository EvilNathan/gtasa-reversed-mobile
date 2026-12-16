// Host tests for ES2RQShaderBinding::Setup (reversed, NOT
// verified on device). The one external it uses,
// glGetUniformLocation (GLES), is stubbed weak here so a real
// GLES definition wins when linked. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/ES2RQShaderBinding.h"

#include <cstdio>
#include <cstring>

// ---- weak stub for the external ---------------------------------

static uint32 g_lastProgram;
static const char* g_lastName;
static int32 g_nextLocation;
static int g_calls;

extern "C" __attribute__((weak)) int32
glGetUniformLocation(uint32 program, const char* name) {
    g_lastProgram = program;
    g_lastName = name;
    g_calls++;
    return g_nextLocation;
}

// ---- helpers -----------------------------------------------------

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

int main() {
    // Ctor sentinel (inline in ES2Shader.h): -2 / dirty.
    ES2RQShaderBinding b;
    CHECK(b.uniformID == -2);
    CHECK(b.isDirty);

    // Setup forwards args verbatim and stores the result.
    g_nextLocation = 7;
    b.Setup(42, "Diffuse");
    CHECK(g_calls == 1);
    CHECK(g_lastProgram == 42);
    CHECK(g_lastName != nullptr &&
          std::strcmp(g_lastName, "Diffuse") == 0);
    CHECK(b.uniformID == 7);
    CHECK(b.isDirty); // untouched by Setup (quirk)

    // isDirty false stays false; pad bytes untouched.
    unsigned char raw[sizeof(ES2RQShaderBinding)];
    std::memset(raw, 0xAB, sizeof(raw));
    ES2RQShaderBinding* p =
        reinterpret_cast<ES2RQShaderBinding*>(raw);
    p->uniformID = -2;
    p->isDirty = false;
    g_nextLocation = -1; // not found: stored verbatim
    p->Setup(0, "Missing");
    CHECK(g_lastProgram == 0);
    CHECK(p->uniformID == -1);
    CHECK(!p->isDirty);
    CHECK(raw[5] == 0xAB && raw[6] == 0xAB && raw[7] == 0xAB);

    // Null name forwarded as-is (no check in the original).
    g_nextLocation = 3;
    b.Setup(9, nullptr);
    CHECK(g_lastName == nullptr);
    CHECK(b.uniformID == 3);

    // Derived binding inherits Setup; only the base word is
    // written, value/numVals untouched.
    ES2VectorBinding v;
    g_nextLocation = 11;
    v.Setup(5, "Ambient");
    CHECK(v.uniformID == 11);
    CHECK(v.isDirty);
    CHECK(v.numVals == 4);
    CHECK(v.value.arr[0] == 1.0f && v.value.arr[3] == 1.0f);

    if (failures == 0)
        std::printf(
            "test_es2_rq_shader_binding: all checks passed\n");
    return failures ? 1 : 0;
}
