// Host tests for ES2Shader (reversed, not device-verified).
// Unreversed externals (GLES, RenderQueue, caches, OS/Hash
// helpers, ES2VectorBinding::Apply, RQMatrix::operator!=)
// are stubbed strong here. No libc/libm/std::/new/delete or
// ES2Shader vtable/typeinfo stubs.

#include "../source/game/Renderer/ES2Shader.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- strong stubs for unreversed externals ----------------------
struct FakeCache { // TDBArray<RQCompiledShader> layout
    uint32 numAlloced, numEntries;
    void* dataPtr;
};
FakeCache pixelShaders asm("pixelShaders");
FakeCache vertexShaders asm("vertexShaders");
void* renderQueue asm("renderQueue");

static int g_process, g_flush, g_mutexObtain, g_mutexRelease;
static int g_checkThread;
void StubProcess(void*) asm("_ZN11RenderQueue7ProcessEv");
void StubProcess(void*) { g_process++; }
void StubFlush(void*) asm("_ZN11RenderQueue5FlushEv");
void StubFlush(void*) { g_flush++; }
void StubMutexObtain(void*) asm("_Z14OS_MutexObtainPv");
void StubMutexObtain(void*) { g_mutexObtain++; }
void StubMutexRelease(void*) asm("_Z15OS_MutexReleasePv");
void StubMutexRelease(void*) { g_mutexRelease++; }
void StubCheckThread() asm("_Z14RQ_CheckThreadv");
void StubCheckThread() { g_checkThread++; }
uint32 StubHashString(const char*) asm("_Z10HashStringPKc");
uint32 StubHashString(const char* s) {
    uint32 h = 2166136261u;
    while (*s)
        h = (h ^ (uint8)*s++) * 16777619u;
    return h;
}
static std::vector<std::string> g_debugOut;
void StubDebugOut(const char*) asm("_Z11OS_DebugOutPKc");
void StubDebugOut(const char* s) { g_debugOut.push_back(s); }

static std::vector<uint32> g_applyIndices;
void ES2VectorBinding::Apply(uint32 index) {
    g_applyIndices.push_back(index);
    if (isDirty && uniformID != -1)
        isDirty = false;
}
bool operator!=(const RQMatrix& a, const RQMatrix& b) {
    return std::memcmp(a.arr, b.arr, sizeof(float) * 16) != 0;
}

// GLES stubs with call recording.
static uint32 g_nextGL = 100;
static int g_createProgram, g_createShader, g_compileShader;
static int g_linkProgram, g_deleteProgram, g_deleteShader;
static int g_compileStatus = 1, g_linkStatus = 1;
static std::vector<uint32> g_usedPrograms, g_deletedShaders;
static std::vector<std::pair<uint32, uint32>> g_attached;
static std::vector<std::string> g_attribNames, g_uniformNames;
static std::vector<std::pair<int32, int32>> g_uniform1i;
static bool g_diffuseMissing;
extern "C" {
uint32 glCreateProgram() { g_createProgram++; return g_nextGL++; }
uint32 glCreateShader(uint32) { g_createShader++; return g_nextGL++; }
void glShaderSource(uint32, int32, const char* const*,
                    const int32*) {}
void glCompileShader(uint32) { g_compileShader++; }
void glGetShaderiv(uint32, uint32 pname, int32* params) {
    CHECK(pname == 0x8B81);
    *params = g_compileStatus;
}
void glGetShaderInfoLog(uint32, int32, int32* length, char* log) {
    *length = 0;
    log[0] = '\0';
}
void glAttachShader(uint32 p, uint32 s) { g_attached.push_back({p, s}); }
void glBindAttribLocation(uint32, uint32 index, const char* name) {
    (void)index;
    g_attribNames.push_back(name);
}
void glLinkProgram(uint32) { g_linkProgram++; }
void glGetProgramiv(uint32, uint32 pname, int32* params) {
    CHECK(pname == 0x8B82);
    *params = g_linkStatus;
}
void glUseProgram(uint32 p) { g_usedPrograms.push_back(p); }
void glDeleteProgram(uint32) { g_deleteProgram++; }
void glDeleteShader(uint32 s) {
    g_deleteShader++;
    g_deletedShaders.push_back(s);
}
int32 glGetUniformLocation(uint32, const char* name) {
    g_uniformNames.push_back(name);
    if (g_diffuseMissing && std::strcmp(name, "Diffuse") == 0)
        return -1;
    return (int32)g_uniformNames.size(); // unique, never -1
}
void glUniform1i(int32 loc, int32 value) {
    g_uniform1i.push_back({loc, value});
}
} // extern "C"

// ---- fake RenderQueue -------------------------------------------
alignas(16) static char g_queue[0x440];
alignas(16) static char g_stream[0x1000];
template <typename T> static T& QField(int off) {
    return *reinterpret_cast<T*>(g_queue + off);
}
static void ResetQueue() {
    std::memset(g_queue, 0, sizeof(g_queue));
    std::memset(g_stream, 0, sizeof(g_stream));
    QField<char*>(0x400) = g_stream + 0x800; // end
    QField<char*>(0x418) = g_stream;         // committed
    QField<char*>(0x420) = g_stream;         // cursor
    renderQueue = g_queue;
    g_process = g_flush = 0;
}

int main() {
    ResetQueue();

    // Ctor defaults + uninitialised owns/flags quirk.
    alignas(16) static char raw[sizeof(ES2Shader)];
    std::memset(raw, 0xAA, sizeof(raw));
    ES2Shader* s = new (raw) ES2Shader();
    CHECK(s->bonesLocation == -1);
    CHECK(s->pixelShader == 0xFFFFFFFFu);
    CHECK(s->vertexShader == 0 && s->fullProgram == 0);
    CHECK((uint8)raw[0x3E0] == 0xAA);
    CHECK((uint8)raw[0x3E8] == 0xAA);
    CHECK(s->flags == 0xAAAAAAAAu);
    for (int i = 0; i < SCV_MAX; i++) {
        CHECK(s->vBindings[i].uniformID == -2);
        CHECK(s->vBindings[i].isDirty);
        CHECK(s->vBindings[i].numVals == 4);
        CHECK(s->vBindings[i].value.arr[0] == 1.0f);
        CHECK(s->vBindings[i].value.arr[3] == 1.0f);
    }
    for (int i = 0; i < SCM_MAX; i++) {
        CHECK(s->mBindings[i].uniformID == -2);
        CHECK(s->mBindings[i].isDirty);
        CHECK(s->mBindings[i].value.arr[0] == 1.0f);
        CHECK(s->mBindings[i].value.arr[1] == 0.0f);
        CHECK(s->mBindings[i].value.arr[15] == 1.0f);
        CHECK(s->mBindings[i].value.dirty);
    }
    CHECK(ES2Shader::aBindings[0].isDirty);
    CHECK(ES2Shader::aBindings[0].value.arr[2] == 1.0f);
    CHECK(ES2Shader::activeShader == nullptr);

    // SetVectorConstant.
    float v2[2] = {2.0f, 3.0f};
    s->vBindings[SCV_FogColor].isDirty = false;
    s->SetVectorConstant(SCV_FogColor, v2, 0);
    CHECK(s->vBindings[SCV_FogColor].numVals == 4); // no-op
    s->SetVectorConstant(SCV_FogColor, v2, 5);
    CHECK(s->vBindings[SCV_FogColor].numVals == 4); // no-op
    s->SetVectorConstant(SCV_FogColor, v2, 2);
    CHECK(s->vBindings[SCV_FogColor].numVals == 2);
    CHECK(s->vBindings[SCV_FogColor].value.arr[0] == 2.0f);
    CHECK(s->vBindings[SCV_FogColor].value.arr[1] == 3.0f);
    CHECK(s->vBindings[SCV_FogColor].value.arr[2] == 1.0f);
    CHECK(s->vBindings[SCV_FogColor].isDirty);
    s->vBindings[SCV_FogColor].isDirty = false;
    s->SetVectorConstant(SCV_FogColor, v2, 2); // unchanged
    CHECK(!s->vBindings[SCV_FogColor].isDirty);
    CHECK(s->vBindings[SCV_FogColor].numVals == 2);

    // SetMatrixConstant.
    float ident[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    s->mBindings[SCM_ViewMatrix].isDirty = false;
    s->mBindings[SCM_ViewMatrix].value.dirty = false;
    s->SetMatrixConstant(SCM_ViewMatrix, ident);
    CHECK(!s->mBindings[SCM_ViewMatrix].isDirty);
    ident[12] = 7.0f;
    s->SetMatrixConstant(SCM_ViewMatrix, ident);
    CHECK(s->mBindings[SCM_ViewMatrix].isDirty);
    CHECK(s->mBindings[SCM_ViewMatrix].value.dirty);
    CHECK(s->mBindings[SCM_ViewMatrix].value.arr[12] == 7.0f);

    // SetColorAttribute writes the shared static.
    float col[4] = {0.1f, 0.2f, 0.3f, 0.4f};
    ES2Shader::aBindings[0].isDirty = false;
    s->SetColorAttribute(col);
    CHECK(ES2Shader::aBindings[0].isDirty);
    CHECK(ES2Shader::aBindings[0].value.arr[3] == 0.4f);

    // CheckCompile success and failure dump.
    g_compileStatus = 1;
    CHECK(s->CheckCompile(42, 0x8B30, "void main(){}"));
    g_compileStatus = 0;
    g_debugOut.clear();
    CHECK(!s->CheckCompile(42, 0x8B30,
                           "void main(){gl_FragColor=vec4(1.0);}"));
    CHECK(g_debugOut.size() == 3);
    if (g_debugOut.size() == 3) {
        CHECK(g_debugOut[0] == "void main(){");
        CHECK(g_debugOut[1] == "    gl_FragColor=vec4(1.0);");
        CHECK(g_debugOut[2] == "}");
    }
    g_compileStatus = 1;

    // Build success: caches, attribs, uniform setup order.
    const char* pix = "void main(){gl_FragColor=vec4(1.0);}";
    const char* vert = "void main(){gl_Position=vec4(0.0);}";
    CHECK(s->Build(pix, vert));
    CHECK(s->ownsPixelShader && s->ownsVertexShader);
    CHECK(pixelShaders.numEntries == 1);
    CHECK(vertexShaders.numEntries == 1);
    CHECK(g_createShader == 2 && g_compileShader == 2);
    CHECK(g_attached.size() == 2);
    CHECK(g_attached[0].second == s->vertexShader); // vertex first
    CHECK(g_attached[1].second == s->pixelShader);
    const char* wantAttribs[7] = {"Position", "TexCoord0", "Normal",
        "GlobalColor", "BoneWeight", "BoneIndices", "Color2"};
    CHECK(g_attribNames.size() == 7);
    for (int i = 0; i < 7 && i < (int)g_attribNames.size(); i++)
        CHECK(g_attribNames[i] == wantAttribs[i]);
    CHECK(ES2Shader::activeShader == s); // Initialize -> SetActive
    CHECK(g_uniform1i.size() == 2);
    CHECK(g_uniform1i[0].second == 0 && g_uniform1i[1].second == 1);
    // Diffuse, EnvMap, 4 matrices, 24 vectors (WaterSpecs
    // between FogColor and ContrastMult), Bones.
    CHECK(g_uniformNames.size() == 31);
    if (g_uniformNames.size() == 31) {
        CHECK(g_uniformNames[0] == "Diffuse");
        CHECK(g_uniformNames[1] == "EnvMap");
        CHECK(g_uniformNames[2] == "ProjMatrix");
        CHECK(g_uniformNames[5] == "NormalMatrix");
        CHECK(g_uniformNames[6] == "AmbientLightColor");
        CHECK(g_uniformNames[6 + 14] == "FogColor");
        CHECK(g_uniformNames[6 + 15] == "WaterSpecs");
        CHECK(g_uniformNames[6 + 16] == "ContrastMult");
        CHECK(g_uniformNames[6 + 23] == "BlueGrade");
        CHECK(g_uniformNames[30] == "Bones");
    }
    CHECK(s->vBindings[SCV_WaterSpecs].uniformID != -2);
    CHECK(s->bonesLocation != -1);

    // Second shader, same sources: cache hit, owns = false.
    ES2Shader* s2 = new ES2Shader();
    int shadersBefore = g_createShader;
    CHECK(s2->Build(pix, vert));
    CHECK(g_createShader == shadersBefore);
    CHECK(!s2->ownsPixelShader && !s2->ownsVertexShader);
    CHECK(s2->pixelShader == s->pixelShader);
    CHECK(pixelShaders.numEntries == 1);

    // Link failure still returns true and dumps both sources.
    g_linkStatus = 0;
    g_debugOut.clear();
    ES2Shader* s3 = new ES2Shader();
    CHECK(s3->Build("void main(){a();}", "void main(){b();}"));
    CHECK(!g_debugOut.empty());
    g_linkStatus = 1;

    // Compile failure returns false, no link.
    g_compileStatus = 0;
    int linksBefore = g_linkProgram;
    ES2Shader* s4 = new ES2Shader();
    CHECK(!s4->Build("broken;", vert));
    CHECK(g_linkProgram == linksBefore);
    g_compileStatus = 1;

    // SetActive / dtor.
    ES2Shader::activeShader = nullptr;
    g_usedPrograms.clear();
    s->SetActive();
    CHECK(ES2Shader::activeShader == s);
    CHECK(g_usedPrograms.size() == 1);
    CHECK(g_usedPrograms[0] == s->fullProgram);
    s->SetActive(); // already active: no glUseProgram
    CHECK(g_usedPrograms.size() == 1);
    int delProg = g_deleteProgram, delShader = g_deleteShader;
    uint32 ownedPix = s->pixelShader, ownedVert = s->vertexShader;
    s->~ES2Shader();
    CHECK(ES2Shader::activeShader == nullptr);
    CHECK(g_usedPrograms.back() == 0);
    CHECK(g_deleteProgram == delProg + 1);
    CHECK(g_deleteShader == delShader + 2);
    CHECK(g_deletedShaders[g_deletedShaders.size() - 2] == ownedPix);
    CHECK(g_deletedShaders.back() == ownedVert);
    // s2 owns nothing: only the program is deleted.
    delShader = g_deleteShader;
    delete s2;
    CHECK(g_deleteShader == delShader);
    delete s3;
    delete s4;

    // Select queue stream.
    ResetQueue();
    ES2Shader* q = new ES2Shader();
    for (int i = 0; i < SCV_MAX; i++)
        q->vBindings[i].uniformID = i;
    for (int i = 0; i < SCM_MAX; i++)
        q->mBindings[i].uniformID = i;
    q->mBindings[SCM_ViewMatrix].isDirty = false;   // skipped
    q->mBindings[SCM_ObjectMatrix].uniformID = -1;  // stays dirty
    ES2Shader::aBindings[0].isDirty = true;
    g_applyIndices.clear();
    q->Select();
    CHECK(g_applyIndices.size() == 24);
    for (uint32 i = 0; i < g_applyIndices.size(); i++)
        CHECK(g_applyIndices[i] == i);
    CHECK(QField<int32>(0x428) == 17);
    CHECK(g_process == 1);
    CHECK(QField<char*>(0x418) == QField<char*>(0x420));
    // Parse: 17, ptr, {5,0,mat}, {4,3,mat}, {7,0,vec}, 8.
    // (ObjectMatrix dirty but uniform -1: absent, still dirty.)
    CHECK(q->mBindings[SCM_ObjectMatrix].isDirty);
    CHECK(!q->mBindings[SCM_ProjectionMatrix].isDirty);
    CHECK(!q->mBindings[SCM_NormalMatrix].isDirty);
    CHECK(!ES2Shader::aBindings[0].isDirty);
    {
        char* p = g_stream;
        auto rdInt = [&]() {
            int32 v = *reinterpret_cast<int32*>(p);
            p += 4;
            return v;
        };
        auto align = [&]() {
            p = reinterpret_cast<char*>(
                (reinterpret_cast<uintptr_t>(p) + 7) & ~(uintptr_t)7);
        };
        CHECK(rdInt() == 17);
        CHECK(*reinterpret_cast<ES2Shader**>(p) == q);
        p += 8;
        CHECK(rdInt() == 5); CHECK(rdInt() == 0); align();
        CHECK(reinterpret_cast<float*>(p)[0] == 1.0f);
        p += 64;
        CHECK(rdInt() == 4); CHECK(rdInt() == 3); align();
        p += 64;
        CHECK(rdInt() == 7); CHECK(rdInt() == 0); align();
        CHECK(reinterpret_cast<float*>(p)[3] == 0.4f);
        p += 16;
        CHECK(rdInt() == 8);
        CHECK(p == QField<char*>(0x420));
    }

    // SetBonesConstant queue stream.
    ResetQueue();
    float bones[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    q->SetBonesConstant(2, bones);
    CHECK(QField<int32>(0x428) == 17);
    CHECK(g_process == 1);
    {
        char* p = g_stream;
        CHECK(*reinterpret_cast<int32*>(p) == 17); p += 4;
        CHECK(*reinterpret_cast<ES2Shader**>(p) == q); p += 8;
        CHECK(*reinterpret_cast<int32*>(p) == 6); p += 4;
        CHECK(*reinterpret_cast<int32*>(p) == 2); p += 4;
        p = reinterpret_cast<char*>(
            (reinterpret_cast<uintptr_t>(p) + 7) & ~(uintptr_t)7);
        CHECK(reinterpret_cast<float*>(p)[7] == 8.0f);
        p += 32;
        CHECK(*reinterpret_cast<int32*>(p) == 8); p += 4;
        CHECK(p == QField<char*>(0x420));
    }
    delete q;

    if (failures == 0)
        std::printf("test_es2_shader: all checks passed\n");
    return failures ? 1 : 0;
}
