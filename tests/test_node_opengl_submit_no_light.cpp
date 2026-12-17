// Host tests for NodeOpenGLSubmitNoLight
// (nodeOpenGLSubmitNoLight.cpp, 5 functions; reversed, NOT
// verified on device). Externals are stubbed weak here,
// ahead of the out-of-line definitions under test, so the
// real definitions win when linked. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Renderer/NodeOpenGLSubmitNoLight.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>

// ---- weak stubs for the externals -------------------------------

static char logBuf[8192];
static int logLen;
static void Log(const char* s) {
    int n = (int)std::strlen(s);
    std::memcpy(logBuf + logLen, s, n + 1);
    logLen += n;
}
static void LogNum(const char* tag, unsigned v) {
    char tmp[32];
    std::snprintf(tmp, sizeof(tmp), "%s%u;", tag, v);
    Log(tmp);
}
static void ResetLog() {
    logLen = 0;
    logBuf[0] = 0;
}

__attribute__((weak)) void emu_glMatrixMode(uint32 mode) {
    LogNum("M", mode);
}
__attribute__((weak)) void emu_glPushAndLoadMatrix(float*) {
    Log("P;");
}
__attribute__((weak)) void emu_glPopMatrix() { Log("p;"); }
__attribute__((weak)) void emu_glBegin(uint32 mode) {
    LogNum("B", mode);
}
__attribute__((weak)) void emu_glEnd() { Log("E;"); }
__attribute__((weak)) void emu_glColor4ubv(const uint8* v) {
    LogNum("C", v[0]);
}
__attribute__((weak)) void emu_glTexCoord2fv(const float* v) {
    LogNum("T", (unsigned)v[0]);
}
__attribute__((weak)) void emu_glVertex3fv(const float* v) {
    LogNum("V", (unsigned)v[0]);
}
static RwError lastError;
__attribute__((weak)) RwError* RwErrorSet(RwError* code) {
    lastError = *code;
    Log("X;");
    return code;
}
__attribute__((weak)) int32 _rwerror(int32 code, ...) {
    return code;
}

// ---- fixture -----------------------------------------------------

static RxObjSpace3DVertex verts[8];
static rwIm3DPool pool;
static RxPipelineNodeParam params;
static RxNodeBodyFn immBody;
static RxNodeBodyFn submitBody;

static void SetupPool() {
    for (int i = 0; i < 8; i++) {
        verts[i].pos = {(float)i, 0, 0};
        verts[i].colour = (uint32)(100 + i);
        verts[i].u = (float)(200 + i);
        verts[i].v = 0;
    }
    pool = {};
    pool.numElements = 8;
    pool.elements = verts;
    params = {};
    params.dataParam = &pool;
    assert(immBody(nullptr, &params) == 1);
    ResetLog();
    lastError = {-1, -1};
}

int main() {
    // Node definitions: name + body (+ nodeInit), rest zero.
    RxNodeDefinition* immDef =
        RxNodeDefinitionGetOpenGLImmInstance();
    assert(std::strcmp(immDef->name,
                       "OpenGLImmInstance.csl") == 0);
    assert(immDef->nodeMethods.nodeBody);
    assert(!immDef->nodeMethods.nodeInit);
    assert(!immDef->nodeMethods.nodeTerm);
    assert(!immDef->nodeMethods.pipelineNodeInit);
    assert(immDef->pipelineNodePrivateDataSize == 0);
    assert(immDef->editable == rxNODEDEFCONST);
    assert(immDef->InputPipesCnt == 0);
    immBody = immDef->nodeMethods.nodeBody;

    RxNodeDefinition* def =
        RxNodeDefinitionGetOpenGLSubmitNoLight();
    assert(std::strcmp(def->name,
                       "OpenGLSubmitNoLight.csl") == 0);
    assert(def->nodeMethods.nodeBody);
    assert(def->nodeMethods.nodeInit);
    assert(!def->nodeMethods.pipelineNodeInit);
    assert(def->pipelineNodePrivateDataSize == 0);
    submitBody = def->nodeMethods.nodeBody;

    // Before nodeInit the conversion table is zero: glBegin(0)
    // even for a valid primType, vertices still emitted.
    SetupPool();
    pool.stash.primType = rwPRIMTYPETRIFAN;
    pool.numElements = 2;
    assert(submitBody(nullptr, nullptr) == 1);
    assert(std::strcmp(logBuf,
                       "M5888;B0;C100;V0;C101;V1;E;") == 0);

    // nodeInit fills the table (argument ignored) and is
    // idempotent.
    assert(def->nodeMethods.nodeInit(nullptr) == 1);
    assert(def->nodeMethods.nodeInit(def) == 1);

    // Non-indexed polyline with texcoords, no LTM.
    SetupPool();
    pool.stash.primType = rwPRIMTYPEPOLYLINE;
    pool.stash.flags = 1;
    pool.numElements = 3;
    assert(submitBody(nullptr, nullptr) == 1);
    assert(std::strcmp(logBuf,
                       "M5888;B3;C100;T200;V0;C101;T201;V1;"
                       "C102;T202;V2;E;") == 0);
    assert(lastError.pluginID == -1);

    // Non-indexed line list drops the odd remainder vertex.
    SetupPool();
    pool.stash.primType = rwPRIMTYPELINELIST;
    pool.numElements = 5;
    assert(submitBody(nullptr, nullptr) == 1);
    assert(std::strcmp(logBuf,
                       "M5888;B1;C100;V0;C101;V1;C102;V2;"
                       "C103;V3;E;") == 0);

    // Non-indexed tri list drops the remainder; < 3 emits none.
    SetupPool();
    pool.stash.primType = rwPRIMTYPETRILIST;
    pool.numElements = 7;
    assert(submitBody(nullptr, nullptr) == 1);
    assert(std::strcmp(logBuf,
                       "M5888;B4;C100;V0;C101;V1;C102;V2;"
                       "C103;V3;C104;V4;C105;V5;E;") == 0);
    SetupPool();
    pool.stash.primType = rwPRIMTYPETRILIST;
    pool.numElements = 2;
    assert(submitBody(nullptr, nullptr) == 1);
    assert(std::strcmp(logBuf, "M5888;B4;E;") == 0);

    // Indexed tri strip / tri list / line list.
    uint16 indices[8] = {7, 5, 3, 1, 0, 2, 4, 6};
    SetupPool();
    pool.stash.primType = rwPRIMTYPETRISTRIP;
    pool.stash.indices = indices;
    pool.stash.numIndices = 4;
    assert(submitBody(nullptr, nullptr) == 1);
    assert(std::strcmp(logBuf,
                       "M5888;B5;C107;V7;C105;V5;C103;V3;"
                       "C101;V1;E;") == 0);
    SetupPool();
    pool.stash.primType = rwPRIMTYPETRILIST;
    pool.stash.indices = indices;
    pool.stash.numIndices = 8; // 2 triangles, remainder dropped
    pool.stash.flags = 1;
    assert(submitBody(nullptr, nullptr) == 1);
    assert(std::strcmp(logBuf,
                       "M5888;B4;C107;T207;V7;C105;T205;V5;"
                       "C103;T203;V3;C101;T201;V1;C100;T200;V0;"
                       "C102;T202;V2;E;") == 0);
    SetupPool();
    pool.stash.primType = rwPRIMTYPELINELIST;
    pool.stash.indices = indices;
    pool.stash.numIndices = 5; // 2 lines, remainder dropped
    assert(submitBody(nullptr, nullptr) == 1);
    assert(std::strcmp(logBuf,
                       "M5888;B1;C107;V7;C105;V5;C103;V3;"
                       "C101;V1;E;") == 0);

    // uint16 count truncation: 0x10002 indices -> 2 vertices.
    static uint16 manyIndices[0x10002];
    SetupPool();
    pool.stash.primType = rwPRIMTYPEPOLYLINE;
    pool.stash.indices = manyIndices;
    pool.stash.numIndices = 0x10002;
    assert(submitBody(nullptr, nullptr) == 1);
    assert(std::strcmp(logBuf, "M5888;B3;C100;V0;C100;V0;E;") ==
           0);

    // LTM: pushed/popped only when non-identity.
    RwMatrixTag ltm = {};
    SetupPool();
    pool.stash.primType = rwPRIMTYPETRIFAN;
    pool.numElements = 1;
    pool.stash.ltm = &ltm;
    assert(submitBody(nullptr, nullptr) == 1);
    assert(std::strcmp(logBuf, "M5888;P;B6;C100;V0;E;p;") == 0);
    SetupPool();
    pool.stash.primType = rwPRIMTYPETRIFAN;
    pool.numElements = 1;
    ltm.flags = 0x20000; // identity
    pool.stash.ltm = &ltm;
    assert(submitBody(nullptr, nullptr) == 1);
    assert(std::strcmp(logBuf, "M5888;B6;C100;V0;E;") == 0);

    // Invalid primTypes 0 and 6: glBegin(0) already ran, error
    // {0, 0x25} reported, glEnd still runs, returns TRUE.
    for (int prim : {0, 6}) {
        SetupPool();
        pool.stash.primType = (RwPrimitiveType)prim;
        assert(submitBody(nullptr, nullptr) == 1);
        assert(std::strcmp(logBuf, "M5888;B0;X;E;") == 0);
        assert(lastError.pluginID == 0);
        assert(lastError.errorCode == 0x25);
    }
    // Same on the indexed path, with LTM pop after the error.
    SetupPool();
    pool.stash.primType = rwPRIMTYPEPOINTLIST;
    pool.stash.indices = indices;
    pool.stash.numIndices = 3;
    ltm.flags = 0;
    pool.stash.ltm = &ltm;
    assert(submitBody(nullptr, nullptr) == 1);
    assert(std::strcmp(logBuf, "M5888;P;B0;X;E;p;") == 0);

    std::printf("test_node_opengl_submit_no_light: ok\n");
    return 0;
}
