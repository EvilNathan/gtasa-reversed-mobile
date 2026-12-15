// Host tests for CCustomBuildingRenderer (reversed, NOT
// verified).
#undef NDEBUG
#include "../source/game/Core/Clock.h"
#include "../source/game/Renderer/CustomBuildingRenderer.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECKF(a, b) CHECK(std::fabs((a) - (b)) < 1e-6f)

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

// ---- stub state ----
static std::string order;
static RwBool cbCreateResult = 1, dnCreateResult = 1;
static RwBool pluginAttachResult = 1;
static int extraPtrCalls;
static uint8* extraPtrResult;
static int32 pipelineId;
static char sentinelDn[8], sentinelCb[8];

// ---- weak stubs for already-reversed symbols (front,
// out-of-line; the strong definitions in their own TUs win
// when linked together) ----
__attribute__((weak)) RwBool CCustomBuildingPipeline::CreatePipe() {
    order += 'a';
    return cbCreateResult;
}
__attribute__((weak)) void CCustomBuildingPipeline::DestroyPipe() {
    order += 'b';
}
__attribute__((weak)) RpAtomic*
CCustomBuildingPipeline::CustomPipeAtomicSetup(RpAtomic*) {
    order += 'c';
    return reinterpret_cast<RpAtomic*>(sentinelCb);
}
__attribute__((weak)) RwBool CCustomBuildingDNPipeline::CreatePipe() {
    order += 'd';
    return dnCreateResult;
}
__attribute__((weak)) void CCustomBuildingDNPipeline::DestroyPipe() {
    order += 'e';
}
__attribute__((weak)) RwBool
CCustomBuildingDNPipeline::ExtraVertColourPluginAttach() {
    order += 'f';
    return pluginAttachResult;
}
__attribute__((weak)) RpAtomic*
CCustomBuildingDNPipeline::CustomPipeAtomicSetup(RpAtomic*) {
    order += 'g';
    return reinterpret_cast<RpAtomic*>(sentinelDn);
}
__attribute__((weak)) uint8*
CCustomBuildingDNPipeline::GetExtraVertColourPtr(RpGeometry*) {
    extraPtrCalls++;
    return extraPtrResult;
}
__attribute__((weak)) float
    CCustomBuildingDNPipeline::m_fDNBalanceParam = -1.0f;
__attribute__((weak)) uint8 CClock::ms_nGameClockHours = 0;
__attribute__((weak)) uint8 CClock::ms_nGameClockMinutes = 0;
__attribute__((weak)) uint16 CClock::ms_nGameClockSeconds = 0;

// ---- strong stub: GetPipelineID is not reversed yet and
// only has a weak inert stub in collision_stubs.cpp ----
int32 StubGetPipelineID(RpAtomic*) asm("_Z13GetPipelineIDP8RpAtomic");
int32 StubGetPipelineID(RpAtomic*) { return pipelineId; }

static char atomicBuf[0xB0], geometryBuf[0x60], extraBuf[0x18],
    prelitBuf[0x10];

static RpAtomic* MakeAtomic(uint32 flags, bool withExtra,
                            bool withPrelit) {
    std::memset(atomicBuf, 0, sizeof(atomicBuf));
    std::memset(geometryBuf, 0, sizeof(geometryBuf));
    At<RpGeometry*>(atomicBuf, 0x30) =
        reinterpret_cast<RpGeometry*>(geometryBuf);
    At<uint32>(geometryBuf, 0x10) = flags;
    At<void*>(geometryBuf, 0x40) = withPrelit ? prelitBuf : nullptr;
    extraPtrResult =
        withExtra ? reinterpret_cast<uint8*>(extraBuf) : nullptr;
    extraPtrCalls = 0;
    order.clear();
    return reinterpret_cast<RpAtomic*>(atomicBuf);
}

static void SetClock(uint8 h, uint8 m, uint16 s = 0) {
    CClock::ms_nGameClockHours = h;
    CClock::ms_nGameClockMinutes = m;
    CClock::ms_nGameClockSeconds = s;
}

int main() {
    // Layout / ctor / dtor.
    CHECK(sizeof(CCustomBuildingRenderer) == 0x1);
    {
        CCustomBuildingRenderer renderer;
        (void)renderer;
    }

    // Initialise: plain first, short-circuit, bool-ify.
    order.clear();
    cbCreateResult = 0;
    dnCreateResult = 1;
    CHECK(!CCustomBuildingRenderer::Initialise());
    CHECK(order == "a");
    order.clear();
    cbCreateResult = 2; // any nonzero passes
    dnCreateResult = 0;
    CHECK(!CCustomBuildingRenderer::Initialise());
    CHECK(order == "ad");
    order.clear();
    dnCreateResult = -3;
    CHECK(CCustomBuildingRenderer::Initialise());
    CHECK(order == "ad");

    // Shutdown order: plain, then DN.
    order.clear();
    CCustomBuildingRenderer::Shutdown();
    CHECK(order == "be");

    // PluginAttach bool-ifies.
    pluginAttachResult = 0;
    CHECK(!CCustomBuildingRenderer::PluginAttach());
    pluginAttachResult = 5;
    CHECK(CCustomBuildingRenderer::PluginAttach());
    pluginAttachResult = -1;
    CHECK(CCustomBuildingRenderer::PluginAttach());

    // AtomicSetup: both flag bits -> DN, extra data not read.
    RpAtomic* atomic = MakeAtomic(0x208, false, false);
    CHECK(CCustomBuildingRenderer::AtomicSetup(atomic) ==
          reinterpret_cast<RpAtomic*>(sentinelDn));
    CHECK(order == "g");
    CHECK(extraPtrCalls == 0);
    // Extra flag bits alongside do not matter.
    atomic = MakeAtomic(0xFFFFFFFFu, false, false);
    CHECK(CCustomBuildingRenderer::AtomicSetup(atomic) ==
          reinterpret_cast<RpAtomic*>(sentinelDn));
    // Missing a flag bit but extra + prelit present -> DN.
    atomic = MakeAtomic(0x200, true, true);
    CHECK(CCustomBuildingRenderer::AtomicSetup(atomic) ==
          reinterpret_cast<RpAtomic*>(sentinelDn));
    CHECK(extraPtrCalls == 1);
    atomic = MakeAtomic(0x008, true, true);
    CHECK(CCustomBuildingRenderer::AtomicSetup(atomic) ==
          reinterpret_cast<RpAtomic*>(sentinelDn));
    atomic = MakeAtomic(0, true, true);
    CHECK(CCustomBuildingRenderer::AtomicSetup(atomic) ==
          reinterpret_cast<RpAtomic*>(sentinelDn));
    // Extra data missing -> plain pipeline.
    atomic = MakeAtomic(0x200, false, true);
    CHECK(CCustomBuildingRenderer::AtomicSetup(atomic) ==
          reinterpret_cast<RpAtomic*>(sentinelCb));
    CHECK(order == "c");
    // Prelit missing -> plain pipeline.
    atomic = MakeAtomic(0x200, true, false);
    CHECK(CCustomBuildingRenderer::AtomicSetup(atomic) ==
          reinterpret_cast<RpAtomic*>(sentinelCb));

    // IsCBPCPipelineAttached: DN id and plain id both match
    // via (id | 4); geometry is not touched on a match.
    atomic = MakeAtomic(0, false, false);
    At<RpGeometry*>(atomicBuf, 0x30) = nullptr;
    pipelineId = static_cast<int32>(0x53F20098u); // DN
    CHECK(CCustomBuildingRenderer::IsCBPCPipelineAttached(atomic) ==
          1);
    pipelineId = static_cast<int32>(0x53F2009Cu); // plain
    CHECK(CCustomBuildingRenderer::IsCBPCPipelineAttached(atomic) ==
          1);
    // Neighbouring id does not match; falls to geometry test.
    pipelineId = static_cast<int32>(0x53F2009Au);
    atomic = MakeAtomic(0, false, false);
    CHECK(CCustomBuildingRenderer::IsCBPCPipelineAttached(atomic) ==
          0);
    pipelineId = 0;
    atomic = MakeAtomic(0x208, false, false);
    CHECK(CCustomBuildingRenderer::IsCBPCPipelineAttached(atomic) ==
          1);
    CHECK(extraPtrCalls == 0);
    atomic = MakeAtomic(0, true, true);
    CHECK(CCustomBuildingRenderer::IsCBPCPipelineAttached(atomic) ==
          1);
    atomic = MakeAtomic(0, true, false);
    CHECK(CCustomBuildingRenderer::IsCBPCPipelineAttached(atomic) ==
          0);
    atomic = MakeAtomic(0, false, true);
    CHECK(CCustomBuildingRenderer::IsCBPCPipelineAttached(atomic) ==
          0);

    // Day/night balance, both entry points identical.
    struct Case {
        uint8 h, m;
        float balance;
    };
    const Case cases[] = {
        {0, 0, 1.0f},   {5, 59, 1.0f},  {6, 0, 1.0f},
        {6, 30, 0.5f},  {6, 59, 1.0f / 60.0f},
        {7, 0, 0.0f},   {12, 0, 0.0f},  {19, 59, 0.0f},
        {20, 0, 0.0f},  {20, 30, 0.5f}, {20, 59, 59.0f / 60.0f},
        {21, 0, 1.0f},  {23, 59, 1.0f},
    };
    for (const Case& c : cases) {
        SetClock(c.h, c.m);
        CCustomBuildingDNPipeline::m_fDNBalanceParam = -1.0f;
        CCustomBuildingRenderer::UpdateDayNightBalanceParam();
        CHECKF(CCustomBuildingDNPipeline::m_fDNBalanceParam,
               c.balance);
        CCustomBuildingDNPipeline::m_fDNBalanceParam = -1.0f;
        CCustomBuildingRenderer::Update();
        CHECKF(CCustomBuildingDNPipeline::m_fDNBalanceParam,
               c.balance);
    }

    // Seconds quirk: the uint16 is read as fp16 bits. Integer
    // 30 contributes ~nothing (not 0.5 minute)...
    SetClock(6, 30, 30);
    CCustomBuildingRenderer::Update();
    CHECKF(CCustomBuildingDNPipeline::m_fDNBalanceParam, 0.5f);
    // ...while the fp16 encoding of 30.0 (0x4F80) contributes
    // exactly half a minute.
    SetClock(6, 29, 0x4F80);
    CCustomBuildingRenderer::Update();
    CHECKF(CCustomBuildingDNPipeline::m_fDNBalanceParam,
           30.5f / 60.0f);
    // fp16 inf seconds -> minutes inf -> night branch.
    SetClock(12, 0, 0x7C00);
    CCustomBuildingRenderer::Update();
    CHECKF(CCustomBuildingDNPipeline::m_fDNBalanceParam, 1.0f);
    // fp16 NaN seconds -> first branch (b.ge shape).
    SetClock(12, 0, 0x7E00);
    CCustomBuildingRenderer::Update();
    CHECKF(CCustomBuildingDNPipeline::m_fDNBalanceParam, 1.0f);

    if (failures == 0) std::printf("all tests passed\n");
    return failures ? 1 : 0;
}
