// Host tests for RQES2Shader free functions (reversed,
// not device-verified). Reversed externals (ES2Shader
// ctor/Build/activeShader, RenderQueue::Process/Flush)
// are stubbed weak; unreversed externals (HashString,
// OS_DebugOut, RQ_CheckThread, OS_Mutex*) and GL imports
// are stubbed strong. pixelShaders/vertexShaders are the
// real definitions from RQES2ShaderFree.cpp. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs (the
// fake vtable below is a plain function-pointer array the
// ctor stub installs, not a _ZTV stub).

#include "../source/game/Renderer/RQES2ShaderFree.h"
#include "../source/game/Renderer/TextureDatabaseRuntime.h"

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

// ---- weak stubs for reversed externals --------------------------
__attribute__((weak)) ES2Shader* ES2Shader::activeShader;

static int g_process, g_flush;
__attribute__((weak)) bool StubProcess(void*)
    asm("_ZN11RenderQueue7ProcessEv");
__attribute__((weak)) bool StubProcess(void*) {
    g_process++;
    return true;
}
__attribute__((weak)) void StubFlush(void*)
    asm("_ZN11RenderQueue5FlushEv");
__attribute__((weak)) void StubFlush(void*) { g_flush++; }

static int g_deletedShaders;
static void FakeDeletingDtor(void* self) {
    g_deletedShaders++;
    ::operator delete(self);
}
static void FakeSlot() {}
static void* g_fakeVtable[7] = {
    (void*)&FakeSlot,          // ~RQShader (complete)
    (void*)&FakeDeletingDtor,  // deleting dtor
    (void*)&FakeSlot, (void*)&FakeSlot, (void*)&FakeSlot,
    (void*)&FakeSlot, (void*)&FakeSlot,
};

static void InitShader(void* self) {
    ES2Shader* s = (ES2Shader*)self;
    *(void**)self = g_fakeVtable;
    for (int i = 0; i < 24; i++)
        s->vBindings[i].uniformID = -2;
    for (int i = 0; i < 4; i++)
        s->mBindings[i].uniformID = -2;
    s->bonesLocation = -1;
    s->pixelShader = 0xFFFFFFFFu;
    s->ownsPixelShader = false;
    s->vertexShader = 0;
    s->ownsVertexShader = false;
    s->fullProgram = 0;
    s->flags = 0xDEAD;
}
__attribute__((weak)) void StubCtorC1(void*)
    asm("_ZN9ES2ShaderC1Ev");
__attribute__((weak)) void StubCtorC1(void* self) {
    InitShader(self);
}
__attribute__((weak)) void StubCtorC2(void*)
    asm("_ZN9ES2ShaderC2Ev");
__attribute__((weak)) void StubCtorC2(void* self) {
    InitShader(self);
}

static std::vector<std::string> g_buildPixel, g_buildVertex;
static std::vector<bool> g_buildResults;
__attribute__((weak)) bool StubBuild(void*, const char*,
                                     const char*)
    asm("_ZN9ES2Shader5BuildEPKcS1_");
__attribute__((weak)) bool StubBuild(void*, const char* pixel,
                                     const char* vertex) {
    g_buildPixel.push_back(pixel);
    g_buildVertex.push_back(vertex);
    bool r = g_buildResults.empty() ? true
                                    : g_buildResults[0];
    if (!g_buildResults.empty())
        g_buildResults.erase(g_buildResults.begin());
    return r;
}

// ---- strong stubs for unreversed externals ----------------------
void* renderQueue asm("renderQueue");
static int g_checkThread, g_mutexObtain, g_mutexRelease;
void StubCheckThread() asm("_Z14RQ_CheckThreadv");
void StubCheckThread() { g_checkThread++; }
void StubMutexObtain(void*) asm("_Z14OS_MutexObtainPv");
void StubMutexObtain(void*) { g_mutexObtain++; }
void StubMutexRelease(void*) asm("_Z15OS_MutexReleasePv");
void StubMutexRelease(void*) { g_mutexRelease++; }
uint32 StubHashString(const char*) asm("_Z10HashStringPKc");
uint32 StubHashString(const char* s) {
    uint32 h = 0;
    while (*s)
        h = h * 31 + (uint8)*s++;
    return h;
}
static std::vector<std::string> g_debugOut;
void StubDebugOut(const char*) asm("_Z11OS_DebugOutPKc");
void StubDebugOut(const char* s) { g_debugOut.push_back(s); }

// ---- recording GL stubs -----------------------------------------
struct GlCall {
    std::string name;
    int32 location, count;
    float values[16];
    const float* ptr;
};
static std::vector<GlCall> g_gl;
static void Record(const char* name, int32 loc, int32 count,
                   const float* v, int nFloats) {
    GlCall c{};
    c.name = name;
    c.location = loc;
    c.count = count;
    c.ptr = v;
    for (int i = 0; i < nFloats && i < 16; i++)
        c.values[i] = v[i];
    g_gl.push_back(c);
}
static const GlCall* FindGl(const char* name, int nth = 0) {
    for (auto& c : g_gl)
        if (c.name == name && nth-- == 0)
            return &c;
    return nullptr;
}
extern "C" {
void glUseProgram(uint32 p) {
    Record("glUseProgram", (int32)p, 0, nullptr, 0);
}
void glUniform1fv(int32 l, int32 n, const float* v) {
    Record("glUniform1fv", l, n, v, 1);
}
void glUniform2fv(int32 l, int32 n, const float* v) {
    Record("glUniform2fv", l, n, v, 2);
}
void glUniform3fv(int32 l, int32 n, const float* v) {
    Record("glUniform3fv", l, n, v, 3);
}
void glUniform4fv(int32 l, int32 n, const float* v) {
    Record("glUniform4fv", l, n, v, 4);
}
void glUniformMatrix3fv(int32 l, int32 n, uint8,
                        const float* v) {
    Record("glUniformMatrix3fv", l, n, v, 9);
}
void glUniformMatrix4fv(int32 l, int32 n, uint8,
                        const float* v) {
    Record("glUniformMatrix4fv", l, n, v, 16);
}
void glVertexAttrib4fv(uint32 i, const float* v) {
    Record("glVertexAttrib4fv", (int32)i, 0, v, 4);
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
    QField<char*>(0x400) = g_stream + 0x800; // queueEnd
    QField<char*>(0x418) = g_stream;         // mainPointer
    QField<char*>(0x420) = g_stream;         // cursor
    renderQueue = g_queue;
    g_process = g_flush = 0;
    g_mutexObtain = g_mutexRelease = 0;
}
template <typename T> static T LoadAt(const char* p) {
    T v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}

int main() {
    // ---- GetCompiledShaderWithCode --------------------------
    {
        TDBArray<RQCompiledShader> cache;
        CHECK(GetCompiledShaderWithCode("abc", cache) ==
              nullptr);
        RQCompiledShader entries[3] = {
            {StubHashString("x"), 11},
            {StubHashString("abc"), 22},
            {StubHashString("abc"), 33}, // duplicate hash
        };
        cache.numAlloced = cache.numEntries = 3;
        cache.dataPtr = entries;
        RQCompiledShader* hit =
            GetCompiledShaderWithCode("abc", cache);
        CHECK(hit == &entries[1]); // first match wins
        CHECK(hit && hit->shader == 22);
        CHECK(GetCompiledShaderWithCode("nope", cache) ==
              nullptr);
        cache.dataPtr = nullptr; // entries is stack-owned
        cache.numAlloced = cache.numEntries = 0;
    }

    // ---- OutputShaderCode -----------------------------------
    g_debugOut.clear();
    OutputShaderCode("void main(){gl_FragColor=vec4(1.0);}");
    CHECK(g_debugOut.size() == 3);
    if (g_debugOut.size() == 3) {
        CHECK(g_debugOut[0] == "void main(){");
        CHECK(g_debugOut[1] ==
              "    gl_FragColor=vec4(1.0);");
        CHECK(g_debugOut[2] == "}");
    }
    g_debugOut.clear();
    OutputShaderCode("a;tail-without-delimiter");
    CHECK(g_debugOut.size() == 1); // tail dropped (quirk)
    CHECK(!g_debugOut.empty() && g_debugOut[0] == "a;");
    g_debugOut.clear();
    OutputShaderCode("{{x;};}"); // bool indent, no nesting
    CHECK(g_debugOut.size() == 6);
    if (g_debugOut.size() == 6) {
        CHECK(g_debugOut[0] == "{");
        CHECK(g_debugOut[1] == "    {");
        CHECK(g_debugOut[2] == "    x;");
        CHECK(g_debugOut[3] == "}");
        CHECK(g_debugOut[4] == ";");
        CHECK(g_debugOut[5] == "}");
    }
    g_debugOut.clear();
    OutputShaderCode("");
    CHECK(g_debugOut.empty());

    // ---- strreplace -----------------------------------------
    {
        char buf[64] = "/*ATBEGIN*/x/*ATBEGIN*/";
        strreplace(buf, "/*ATBEGIN*/", "/*ATBEGIN  ");
        CHECK(std::strcmp(buf, "/*ATBEGIN  x/*ATBEGIN  ") ==
              0);
        char buf2[64] = "hello";
        strreplace(buf2, "zzz", "yyy");
        CHECK(std::strcmp(buf2, "hello") == 0);
        char buf3[64] = "aXXb";
        strreplace(buf3, "XX", "YYY"); // longer overwrites
        CHECK(std::strcmp(buf3, "aYYY") == 0);
    }

    // ---- RQCreateShader / RQDeleteShader enqueue ------------
    ResetQueue();
    const char* pixel = "PIXEL";
    const char* vertex = "VERTEX";
    RQShader* created = RQCreateShader(pixel, vertex, 0x1234);
    CHECK(created != nullptr);
    CHECK(QField<int32>(0x428) == 16); // curQueueingCommand
    CHECK(LoadAt<int32>(g_stream) == 16);
    CHECK(LoadAt<RQShader*>(g_stream + 4) == created);
    CHECK(LoadAt<const char*>(g_stream + 12) == pixel);
    CHECK(LoadAt<const char*>(g_stream + 20) == vertex);
    CHECK(LoadAt<uint32>(g_stream + 28) == 0x1234);
    CHECK(QField<char*>(0x420) == g_stream + 0x20);
    CHECK(QField<char*>(0x418) == g_stream + 0x20);
    CHECK(g_process == 1 && g_flush == 0);
    CHECK(g_mutexObtain == 0 && g_mutexRelease == 0);

    // multiThread + useMutex + near-full queue: mutex pair,
    // no Process, Flush runs.
    ResetQueue();
    QField<uint8>(0x3E8) = 1; // multiThread
    QField<uint8>(0x3E9) = 1; // useMutex
    QField<char*>(0x400) = g_stream + 0x400; // queueEnd
    RQDeleteShader(created);
    CHECK(QField<int32>(0x428) == 18);
    CHECK(LoadAt<int32>(g_stream) == 18);
    CHECK(LoadAt<RQShader*>(g_stream + 4) == created);
    CHECK(QField<char*>(0x420) == g_stream + 0x0C);
    CHECK(g_mutexObtain == 1 && g_mutexRelease == 1);
    CHECK(g_process == 0 && g_flush == 1);

    // ---- RQ_Command_rqDeleteShader --------------------------
    {
        alignas(16) char buf[16];
        std::memset(buf, 0, sizeof(buf));
        char* p = buf;
        int before = g_deletedShaders;
        RQ_Command_rqDeleteShader(p); // null shader
        CHECK(p == buf + 8);
        CHECK(g_deletedShaders == before);
        std::memcpy(buf, &created, sizeof(created));
        p = buf;
        RQ_Command_rqDeleteShader(p);
        CHECK(p == buf + 8);
        CHECK(g_deletedShaders == before + 1);
    }

    // ---- RQ_Command_rqBuildShader ---------------------------
    {
        ES2Shader* shader = new ES2Shader;
        auto runBuild = [&](const char* pix, const char* vert,
                            uint32 flags) {
            alignas(16) char buf[0x20];
            char* pixCopy = (char*)std::malloc(
                std::strlen(pix) + 1);
            char* vertCopy = (char*)std::malloc(
                std::strlen(vert) + 1);
            std::strcpy(pixCopy, pix);
            std::strcpy(vertCopy, vert);
            std::memcpy(buf, &shader, 8);
            std::memcpy(buf + 8, &pixCopy, 8);
            std::memcpy(buf + 0x10, &vertCopy, 8);
            std::memcpy(buf + 0x18, &flags, 4);
            char* p = buf;
            RQ_Command_rqBuildShader(p);
            CHECK(p == buf + 0x1C);
        };
        g_buildPixel.clear();
        g_buildVertex.clear();
        g_buildResults = {true};
        runBuild("P1", "V1", 7);
        CHECK(g_buildPixel.size() == 1 &&
              g_buildPixel[0] == "P1");
        CHECK(g_buildVertex.size() == 1 &&
              g_buildVertex[0] == "V1");
        CHECK(shader->flags == 7);

        // First build fails: retry with AT markers patched.
        g_buildPixel.clear();
        g_buildVertex.clear();
        g_buildResults = {false, true};
        shader->flags = 0xDEAD;
        runBuild("/*ATBEGIN*/x/*ATEND*/", "V2", 9);
        CHECK(g_buildPixel.size() == 2);
        if (g_buildPixel.size() == 2) {
            CHECK(g_buildPixel[0] ==
                  "/*ATBEGIN*/x/*ATEND*/");
            CHECK(g_buildPixel[1] ==
                  "/*ATBEGIN  x  ATEND*/");
        }
        CHECK(g_buildVertex.size() == 2 &&
              g_buildVertex[1] == "V2");
        CHECK(shader->flags == 9);
        delete shader;
    }

    // ---- RQ_Command_rqSelectShader --------------------------
    {
        ES2Shader* shader = new ES2Shader;
        shader->fullProgram = 77;
        shader->vBindings[2].uniformID = 10;
        shader->vBindings[3].uniformID = -1; // skipped
        shader->mBindings[1].uniformID = 20;
        shader->mBindings[0].uniformID = -5; // skipped
        shader->bonesLocation = 30;
        ES2Shader::activeShader = nullptr;
        g_gl.clear();
        g_checkThread = 0;

        alignas(16) static char buf[0x400];
        std::memset(buf, 0, sizeof(buf));
        char* w = buf;
        auto writePtr = [&](const void* v) {
            std::memcpy(w, &v, 8);
            w += 8;
        };
        auto writeInt = [&](int32 v) {
            std::memcpy(w, &v, 4);
            w += 4;
        };
        auto alignW = [&]() {
            w = (char*)(((std::uintptr_t)w + 7) &
                        ~std::uintptr_t(7));
        };
        auto writeFloats = [&](const float* v, int n) {
            std::memcpy(w, v, sizeof(float) * n);
            w += sizeof(float) * n;
        };
        // {sub, index, align8, data[size]}
        auto subData = [&](int32 sub, int32 index,
                           const float* v, int nFloats,
                           int advance) {
            writeInt(sub);
            writeInt(index);
            alignW();
            char* data = w;
            writeFloats(v, nFloats);
            w = data + advance;
        };
        writePtr(shader);
        float f1[1] = {1.5f};
        subData(0, 2, f1, 1, 8);
        float f2[2] = {2, 3};
        subData(1, 3, f2, 2, 0x10); // loc -1: no GL call
        float f3[3] = {4, 5, 6};
        subData(2, 2, f3, 3, 0x10);
        float f4[4] = {7, 8, 9, 10};
        subData(3, 2, f4, 4, 0x10);
        float mat[16];
        for (int i = 0; i < 16; i++)
            mat[i] = (float)i;
        subData(4, 1, mat, 16, 0x40);
        subData(5, 0, mat, 16, 0x40); // loc -5: no GL call
        subData(7, 99, f4, 4, 0x10);  // colour attribute
        // Bones: {6, count, data at align8(countField + 11)}
        writeInt(6);
        char* countField = w;
        writeInt(2);
        w = (char*)(((std::uintptr_t)(countField + 11) + 7) &
                    ~std::uintptr_t(7));
        float bones[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        writeFloats(bones, 8);
        // Unknown subcommand: consumes {sub, index} only.
        writeInt(9);
        writeInt(2);
        writeInt(8); // end

        char* p = buf;
        RQ_Command_rqSelectShader(p);
        CHECK(p == w);
        CHECK(g_checkThread == 1);
        CHECK(ES2Shader::activeShader == shader);
        const GlCall* use = FindGl("glUseProgram");
        CHECK(use && use->location == 77);
        const GlCall* u1 = FindGl("glUniform1fv");
        CHECK(u1 && u1->location == 10 && u1->count == 1 &&
              u1->values[0] == 1.5f);
        CHECK(FindGl("glUniform2fv") == nullptr);
        const GlCall* u3 = FindGl("glUniform3fv");
        CHECK(u3 && u3->location == 10 &&
              u3->values[2] == 6.0f);
        const GlCall* u4 = FindGl("glUniform4fv", 0);
        CHECK(u4 && u4->location == 10 && u4->count == 1 &&
              u4->values[3] == 10.0f);
        const GlCall* m3 = FindGl("glUniformMatrix3fv");
        CHECK(m3 && m3->location == 20);
        if (m3) {
            float expect[9] = {0, 1, 2, 4, 5, 6, 8, 9, 10};
            CHECK(std::memcmp(m3->values, expect,
                              sizeof(expect)) == 0);
        }
        CHECK(FindGl("glUniformMatrix4fv") == nullptr);
        const GlCall* attr = FindGl("glVertexAttrib4fv");
        CHECK(attr && attr->location == 3 &&
              attr->values[0] == 7.0f);
        const GlCall* boneCall = FindGl("glUniform4fv", 1);
        CHECK(boneCall && boneCall->location == 30 &&
              boneCall->count == 2 &&
              boneCall->values[0] == 1.0f);

        // Same shader again: no glUseProgram, immediate end.
        g_gl.clear();
        std::memset(buf, 0, sizeof(buf));
        w = buf;
        writePtr(shader);
        writeInt(8);
        p = buf;
        RQ_Command_rqSelectShader(p);
        CHECK(p == w);
        CHECK(g_gl.empty());
        CHECK(g_checkThread == 2);

        // Bones with negative location: consumed, no GL.
        shader->bonesLocation = -1;
        std::memset(buf, 0, sizeof(buf));
        w = buf;
        writePtr(shader);
        writeInt(6);
        countField = w;
        writeInt(1);
        w = (char*)(((std::uintptr_t)(countField + 11) + 7) &
                    ~std::uintptr_t(7));
        writeFloats(bones, 4);
        writeInt(8);
        p = buf;
        RQ_Command_rqSelectShader(p);
        CHECK(p == w);
        CHECK(g_gl.empty());

        ES2Shader::activeShader = nullptr;
        delete shader;
    }

    if (failures == 0)
        std::printf("test_rq_es2_shader_free: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
