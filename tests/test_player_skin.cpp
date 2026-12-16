// Host tests for CPlayerSkin. No device, no game process.
// CTxdStore (already reversed) is stubbed weak at the front with
// recording fakes so this TU links standalone; the RenderWare
// externals get weak recording fakes with the original mangled
// names. RenderFrontendSkinEdit is NOT called: as reversed it
// dereferences address 0x8 (null clump frame, TERAMATI), so only
// its link surface is stubbed here.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Animation/RpAnimBlend.h" // RwFrame, RpClump
#include "../source/game/Core/Timer.h"            // CTimer
#include "../source/game/Renderer/PlayerSkin.h"
#include "../source/game/Renderer/TxdStore.h" // CTxdStore, RwTexture

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- recording state ------------------------------------------------
static std::vector<std::string> g_log;
static int32 g_addSlotResult = 42;
static RwTexture* g_readResult = nullptr;
static std::string g_readName;
static bool g_readMaskNull = false;

#define WEAK __attribute__((weak))

// ---- CTxdStore weak stubs (reversed elsewhere) ----------------------
WEAK int32 CTxdStore::AddTxdSlot(const char* name, const char* dbname,
                                 bool keepCPU) {
    g_log.push_back(std::string("AddTxdSlot:") + name + ":" + dbname +
                    (keepCPU ? ":1" : ":0"));
    return g_addSlotResult;
}
WEAK void CTxdStore::Create(int32 slot) {
    g_log.push_back("Create:" + std::to_string(slot));
}
WEAK void CTxdStore::AddRef(int32 slot) {
    g_log.push_back("AddRef:" + std::to_string(slot));
}
WEAK void CTxdStore::RemoveTxdSlot(int32 slot) {
    g_log.push_back("RemoveTxdSlot:" + std::to_string(slot));
}
WEAK void CTxdStore::PushCurrentTxd() { g_log.push_back("Push"); }
WEAK void CTxdStore::SetCurrentTxd(int32 slot, const char* dbname) {
    g_log.push_back("SetCurrent:" + std::to_string(slot) +
                    (dbname ? ":dbname" : ":null"));
}
WEAK void CTxdStore::PopCurrentTxd() { g_log.push_back("Pop"); }

// ---- RenderWare weak recording fakes --------------------------------
struct RwRGBAReal;
enum RwOpCombineType : int32;

WEAK RwTexture* RwTextureRead(const char* name, const char* mask) {
    g_log.push_back("Read");
    g_readName = name;
    g_readMaskNull = mask == nullptr;
    return g_readResult;
}
WEAK RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag*,
                               RwOpCombineType) {
    g_log.push_back("Transform");
    return frame;
}
WEAK RwFrame* RwFrameTranslate(RwFrame* frame, const RwV3d*,
                               RwOpCombineType) {
    g_log.push_back("Translate");
    return frame;
}
WEAK RwFrame* RwFrameRotate(RwFrame* frame, const RwV3d*, float,
                            RwOpCombineType) {
    g_log.push_back("Rotate");
    return frame;
}
WEAK RwFrame* RwFrameUpdateObjects(RwFrame* frame) {
    g_log.push_back("UpdateObjects");
    return frame;
}
WEAK void SetAmbientColours(RwRGBAReal*) { g_log.push_back("Ambient"); }
WEAK void RpClumpRender(RpClump*) { g_log.push_back("ClumpRender"); }

// ---- globals the TU touches (strong, inert) -------------------------
char gString[256] asm("gString");
alignas(16) char stub_scene[0x20] asm("Scene");
uint32 CTimer::m_snTimeInMillisecondsPauseMode = 0;

static bool LogEq(std::vector<std::string> expected) {
    if (g_log != expected) {
        std::printf("log mismatch, got:");
        for (const auto& e : g_log) std::printf(" [%s]", e.c_str());
        std::printf("\n");
        return false;
    }
    return true;
}

int main() {
    // Initialise: AddTxdSlot("skin","player",false) -> Create ->
    // AddRef, slot stored in the uint32 m_txdSlot.
    g_log.clear();
    CPlayerSkin::Initialise();
    CHECK(CPlayerSkin::m_txdSlot == 42u);
    CHECK(LogEq({"AddTxdSlot:skin:player:0", "Create:42", "AddRef:42"}));

    // Shutdown removes the stored slot.
    g_log.clear();
    CPlayerSkin::Shutdown();
    CHECK(LogEq({"RemoveTxdSlot:42"}));

    // GetSkinTexture hit: push/set/read/pop, texture returned,
    // gString untouched.
    RwTexture tex{};
    g_readResult = &tex;
    std::strcpy(gString, "sentinel");
    g_log.clear();
    CHECK(CPlayerSkin::GetSkinTexture("cj") == &tex);
    CHECK(g_readName == "cj" && g_readMaskNull);
    CHECK(LogEq({"Push", "SetCurrent:42:null", "Read", "Pop"}));
    CHECK(std::strcmp(gString, "sentinel") == 0);

    // Miss with a normal name: fallback path formatted, nullptr
    // returned (quirk: fallback never read).
    g_readResult = nullptr;
    g_log.clear();
    CHECK(CPlayerSkin::GetSkinTexture("cj") == nullptr);
    CHECK(LogEq({"Push", "SetCurrent:42:null", "Read", "Pop"}));
    CHECK(std::strcmp(gString, "skins\\cj.bmp") == 0);

    // Miss with the magic name: generic player path.
    CHECK(CPlayerSkin::GetSkinTexture("$$\"\"") == nullptr);
    CHECK(std::strcmp(gString, "models\\generic\\player.bmp") == 0);

    // Miss with empty name: generic player path (name[0] check).
    CHECK(CPlayerSkin::GetSkinTexture("") == nullptr);
    CHECK(std::strcmp(gString, "models\\generic\\player.bmp") == 0);

    // Empty frontend edit brackets: callable, no side effects.
    g_log.clear();
    CPlayerSkin::BeginFrontendSkinEdit();
    CPlayerSkin::EndFrontendSkinEdit();
    CHECK(g_log.empty());

    if (failures == 0) std::printf("test_player_skin: OK\n");
    return failures ? 1 : 0;
}
