// Host tests for FxPrimBP_c. Symbols already reversed
// elsewhere (List_c, FxInfoManager_c dtor/Load,
// FxMemoryPool_c::GetMem, g_fxMan) are stubbed weak at the
// front, out of line; unreversed externals (RwTextureDestroy,
// ReadLine) are stubbed strong and inert. The class is
// abstract (all 8 vtable slots pure in the original, D0
// brk #1 trap), so tests construct a concrete TestPrimBP.
// No libc/std::/new/delete or vtable/typeinfo stubs; vptr
// is never asserted.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#undef NDEBUG
#include <cassert>
#define CHECK(cond) assert(cond)

#include "../source/game/Fx/FxPrimBP.h"

// --- recording state ------------------------------------------
static std::vector<void*> destroyedTextures;
static std::vector<std::string> fileLines;
static unsigned long fileLinePos = 0;
static std::vector<int32> readLineSizes;
static std::vector<unsigned long long> readLineFiles;
static std::vector<int32> poolSizes;
static std::vector<int32> poolAligns;
static std::vector<void*> poolPtrs;
static std::vector<void*> infoManDtorThis;
static std::vector<void*> infoManLoadThis;
static std::vector<int32> infoManLoadVersions;
static int listCtorCalls = 0;
static int listDtorCalls = 0;

extern uint8 g_fxMan[] asm("g_fxMan");
__attribute__((weak)) alignas(16) uint8 g_fxManData[0x118]
    asm("g_fxMan");

// --- weak stubs: already reversed -----------------------------
__attribute__((weak)) List_c::List_c()
    : m_head(nullptr), m_tail(nullptr), m_numItems(0) {
    ++listCtorCalls;
}
__attribute__((weak)) List_c::~List_c() { ++listDtorCalls; }

void InfoManDtorStub(void* man) asm("_ZN15FxInfoManager_cD2Ev");
__attribute__((weak)) void InfoManDtorStub(void* man) {
    infoManDtorThis.push_back(man);
}
void InfoManLoadStub(void* man, unsigned long long file,
                     int32 version)
    asm("_ZN15FxInfoManager_c4LoadEyi");
__attribute__((weak)) void InfoManLoadStub(void* man,
                                           unsigned long long,
                                           int32 version) {
    infoManLoadThis.push_back(man);
    infoManLoadVersions.push_back(version);
}

alignas(16) static uint8 poolArena[8192];
static unsigned long poolBump = 0;
uint8* PoolGetMemStub(void* pool, int32 size, int32 align)
    asm("_ZN14FxMemoryPool_c6GetMemEii");
__attribute__((weak)) uint8* PoolGetMemStub(void* pool,
                                            int32 size,
                                            int32 align) {
    poolPtrs.push_back(pool);
    poolSizes.push_back(size);
    poolAligns.push_back(align);
    poolBump = (poolBump + 15) & ~15ul;
    uint8* mem = poolArena + poolBump;
    poolBump += size > 0 ? size : 0;
    return mem;
}

// --- strong stubs: not yet reversed / pure-virtual slots ------
void RwTextureDestroyStub(RwTexture* texture)
    asm("_Z16RwTextureDestroyP9RwTexture");
void RwTextureDestroyStub(RwTexture* texture) {
    destroyedTextures.push_back(texture);
}

uint8 ReadLineStub(unsigned long long file, char* buf, int32 size)
    asm("_Z8ReadLineyPci");
uint8 ReadLineStub(unsigned long long file, char* buf,
                   int32 size) {
    readLineFiles.push_back(file);
    readLineSizes.push_back(size);
    if (fileLinePos >= fileLines.size()) {
        buf[0] = '\0';
        return 0;
    }
    std::strncpy(buf, fileLines[fileLinePos++].c_str(), size - 1);
    buf[size - 1] = '\0';
    return 1;
}

// Concrete derived class to instantiate the abstract base.
// Load forwards to the pure base body under test; the rest
// are inert (pure in the original, no bodies exist there).
class TestPrimBP : public FxPrimBP_c {
public:
    uint8 Load(unsigned long long file, int32 version,
               FxName32_t* names) override {
        return FxPrimBP_c::Load(file, version, names);
    }
    uint8 LoadTextures(FxName32_t*, int32) override {
        return 0;
    }
    FxPrim_c* CreateInstance() override { return nullptr; }
    int32 Update(float) override { return 0; }
    void Render(RwCamera*, uint32, float, uint8) override {}
    uint8 FreePrtFromPrim(FxSystem_c*) override { return 0; }
};

static void ResetFile(std::vector<std::string> lines) {
    fileLines = lines;
    fileLinePos = 0;
    readLineSizes.clear();
    readLineFiles.clear();
}

static void ResetPool() {
    std::memset(poolArena, 0xAB, sizeof(poolArena));
    poolBump = 0;
    poolSizes.clear();
    poolAligns.clear();
    poolPtrs.clear();
}

int main() {
    // --- ctor: textures nulled, list constructed ---
    {
        int ctorsBefore = listCtorCalls;
        TestPrimBP bp;
        CHECK(bp.m_texturePtr == nullptr);
        CHECK(bp.m_texturePtr2 == nullptr);
        CHECK(bp.m_texturePtr3 == nullptr);
        CHECK(bp.m_texturePtr4 == nullptr);
        CHECK(listCtorCalls == ctorsBefore + 1);
        CHECK(bp.m_particleList.m_head == nullptr);
        CHECK(bp.m_particleList.m_tail == nullptr);
        CHECK(bp.m_particleList.m_numItems == 0);
    }

    // --- dtor: textures 1-3 destroyed+null, 4 leaks ---
    {
        destroyedTextures.clear();
        infoManDtorThis.clear();
        int dtorsBefore = listDtorCalls;
        alignas(8) static uint8 tex[4][8];
        TestPrimBP* bp = new TestPrimBP();
        bp->m_texturePtr = reinterpret_cast<RwTexture*>(tex[0]);
        bp->m_texturePtr2 = reinterpret_cast<RwTexture*>(tex[1]);
        bp->m_texturePtr3 = reinterpret_cast<RwTexture*>(tex[2]);
        bp->m_texturePtr4 = reinterpret_cast<RwTexture*>(tex[3]);
        void* infoMan = &bp->m_fxInfoMan;
        delete bp;
        CHECK(destroyedTextures.size() == 3);
        CHECK(destroyedTextures[0] == tex[0]);
        CHECK(destroyedTextures[1] == tex[1]);
        CHECK(destroyedTextures[2] == tex[2]);
        CHECK(infoManDtorThis.size() == 1);
        CHECK(infoManDtorThis[0] == infoMan);
        CHECK(listDtorCalls == dtorsBefore + 1);
    }
    // Dtor with null textures destroys nothing.
    {
        destroyedTextures.clear();
        TestPrimBP bp;
    }
    CHECK(destroyedTextures.empty());

    // --- GetRWMatrix: identity when m_matVals_i16 null ---
    {
        TestPrimBP bp;
        bp.m_matVals_i16 = nullptr;
        RwMatrixTag m;
        std::memset(static_cast<void*>(&m), 0xAB, sizeof(m));
        RwMatrixTag* ret = bp.GetRWMatrix(&m);
        // Quirk: x0 left holding `this` in the original.
        CHECK(ret == reinterpret_cast<RwMatrixTag*>(&bp));
        CHECK(m.right.x == 1.0f && m.right.y == 0.0f &&
              m.right.z == 0.0f);
        CHECK(m.up.x == 0.0f && m.up.y == 1.0f &&
              m.up.z == 0.0f);
        CHECK(m.at.x == 0.0f && m.at.y == 0.0f &&
              m.at.z == 1.0f);
        CHECK(m.pos.x == 0.0f && m.pos.y == 0.0f &&
              m.pos.z == 0.0f);
        // flags/pads untouched.
        CHECK(m.flags == 0xABABABABu);
        CHECK(m.pad1 == 0xABABABABu);
        CHECK(m.pad2 == 0xABABABABu);
        CHECK(m.pad3 == 0xABABABABu);
    }

    // --- GetRWMatrix: fixed-point values / 32767 ---
    {
        TestPrimBP bp;
        int16 vals[12] = {32767, -32767, 0,     16384,
                          -16384, 1,     -1,    100,
                          -100,   32767, 0,     -32767};
        bp.m_matVals_i16 = vals;
        RwMatrixTag m;
        std::memset(static_cast<void*>(&m), 0xAB, sizeof(m));
        bp.GetRWMatrix(&m);
        CHECK(m.right.x == 1.0f);
        CHECK(m.right.y == -1.0f);
        CHECK(m.right.z == 0.0f);
        CHECK(m.up.x == 16384.0f / 32767.0f);
        CHECK(m.up.y == -16384.0f / 32767.0f);
        CHECK(m.up.z == 1.0f / 32767.0f);
        CHECK(m.at.x == -1.0f / 32767.0f);
        CHECK(m.at.y == 100.0f / 32767.0f);
        CHECK(m.at.z == -100.0f / 32767.0f);
        CHECK(m.pos.x == 1.0f);
        CHECK(m.pos.y == 0.0f);
        CHECK(m.pos.z == -1.0f);
        CHECK(m.flags == 0xABABABABu);
        CHECK(m.pad3 == 0xABABABABu);
    }

    // --- Load: identity matrix, version < 102 ---
    {
        ResetPool();
        infoManLoadThis.clear();
        infoManLoadVersions.clear();
        ResetFile({"FX_PRIM_DATA:", "TYPE EMITTER",
                   "MATRIX 1 0 0 0 1 0 0 0 1 0 0 0",
                   "TEXTURE tex_one", "ALPHA 1", "SRCBLEND 5",
                   "DSTBLEND 6"});
        TestPrimBP bp;
        bp.m_matVals_i16 = reinterpret_cast<int16*>(poolArena);
        FxName32_t names[4];
        std::memset(names, 0xAB, sizeof(names));
        uint8 result = bp.Load(0x1234, 101, names);
        CHECK(result == 1);
        CHECK(bp.m_matVals_i16 == nullptr);
        CHECK(poolSizes.empty()); // identity: no allocation
        CHECK(std::strcmp(names[0].m_name, "tex_one") == 0);
        // Names 2-4 untouched below version 102.
        CHECK(static_cast<uint8>(names[1].m_name[0]) == 0xAB);
        CHECK(bp.m_alphaOn == 1);
        CHECK(bp.m_srcBlendId == 5);
        CHECK(bp.m_dstBlendId == 6);
        CHECK(fileLinePos == 7);
        for (int32 size : readLineSizes) {
            CHECK(size == 0x100);
        }
        for (unsigned long long f : readLineFiles) {
            CHECK(f == 0x1234);
        }
        CHECK(infoManLoadThis.size() == 1);
        CHECK(infoManLoadThis[0] ==
              static_cast<void*>(&bp.m_fxInfoMan));
        CHECK(infoManLoadVersions[0] == 101);
    }

    // --- Load: non-identity, version >= 102, truncation ---
    {
        ResetPool();
        infoManLoadVersions.clear();
        ResetFile({"FX_PRIM_DATA:", "TYPE EMITTER",
                   "MATRIX 0.5 -1 2 0 1 0 0 0 1 10 -0.25 0.1",
                   "TEXTURE t1", "TEXTURE2 t2", "TEXTURE3 t3",
                   "TEXTURE4 t4", "ALPHA 257", "SRCBLEND -3",
                   "DSTBLEND 300"});
        TestPrimBP bp;
        FxName32_t names[4];
        uint8 result = bp.Load(7, 102, names);
        CHECK(result == 1);
        CHECK(poolSizes.size() == 1);
        CHECK(poolSizes[0] == 0x18);
        CHECK(poolAligns[0] == 2); // align 2 quirk
        CHECK(poolPtrs[0] == g_fxMan + 0x100);
        CHECK(bp.m_matVals_i16 != nullptr);
        CHECK(bp.m_matVals_i16[0] ==
              static_cast<int16>(static_cast<int32>(0.5f * 32767.0f)));
        CHECK(bp.m_matVals_i16[1] == -32767);
        // 2 * 32767 = 65534 truncates to int16 -2.
        CHECK(bp.m_matVals_i16[2] == -2);
        CHECK(bp.m_matVals_i16[3] == 0);
        CHECK(bp.m_matVals_i16[4] == 32767);
        // 10 * 32767 = 327670 truncates to int16.
        CHECK(bp.m_matVals_i16[9] ==
              static_cast<int16>(327670));
        CHECK(bp.m_matVals_i16[10] ==
              static_cast<int16>(
                  static_cast<int32>(-0.25f * 32767.0f)));
        CHECK(std::strcmp(names[0].m_name, "t1") == 0);
        CHECK(std::strcmp(names[1].m_name, "t2") == 0);
        CHECK(std::strcmp(names[2].m_name, "t3") == 0);
        CHECK(std::strcmp(names[3].m_name, "t4") == 0);
        CHECK(bp.m_alphaOn == 1);      // 257 truncated to uint8
        CHECK(bp.m_srcBlendId == -3);
        CHECK(bp.m_dstBlendId == 44);  // 300 truncated to int8
        CHECK(fileLinePos == 10);
        CHECK(infoManLoadVersions.size() == 1);
        CHECK(infoManLoadVersions[0] == 102);
    }

    // --- Load: garbage/short file still returns 1 ---
    {
        ResetPool();
        ResetFile({"only one line"});
        TestPrimBP bp;
        FxName32_t names[4];
        std::memset(names, 0, sizeof(names));
        // Remaining lines read as empty; sscanf leaves the
        // matrix floats uninitialised in the original, so
        // only the return value / line count are asserted.
        CHECK(bp.Load(9, 200, names) == 1);
        CHECK(readLineSizes.size() == 10);
    }

    std::printf("test_fx_prim_bp: all checks passed\n");
    return 0;
}
