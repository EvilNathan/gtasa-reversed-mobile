// Host tests for CTagManager (reversed, not verified on device).
// Already-reversed externals (CVisibilityPlugins user value,
// CGarages::TriggerMessage, CGenericGameStorage work buffer,
// CModelInfo::ms_modelInfoPtrs, TheCamera) are weak recording
// stubs, defined up front; the strong definitions win when the
// real TUs are linked instead.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

#include "../source/game/Core/Entity.h" // CEntity layout, CRect
#include "../source/game/Core/TagManager.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& F(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// ---- weak stubs for already-reversed symbols ----
static std::unordered_map<void*, uint16> g_userValue;
static int g_setUserCalls = 0;
static int g_getUserCalls = 0;
static std::string g_messageId;
static int g_messageNumber1 = 0, g_messageDuration = 0, g_messageNumber2 = 0;
static int g_messageCalls = 0;
static std::vector<uint8> g_saveBuffer;
static std::vector<uint8> g_loadBuffer;
static std::size_t g_loadPos = 0;

#define WSTUB(ret, name, mangled, args)                                  \
    extern "C" __attribute__((weak)) ret name args asm(mangled);         \
    extern "C" __attribute__((weak)) ret name args

WSTUB(void, stub_SetUserValue,
      "_ZN18CVisibilityPlugins12SetUserValueEP8RpAtomict",
      (void* atomic, uint16 value)) {
    g_userValue[atomic] = value;
    ++g_setUserCalls;
}
WSTUB(uint16, stub_GetUserValue,
      "_ZN18CVisibilityPlugins12GetUserValueEP8RpAtomic", (void* atomic)) {
    ++g_getUserCalls;
    auto it = g_userValue.find(atomic);
    return it == g_userValue.end() ? 0 : it->second;
}
WSTUB(void, stub_TriggerMessage, "_ZN8CGarages14TriggerMessageEPcsts",
      (char* id, int16 number1, uint16 duration, int16 number2)) {
    g_messageId = id;
    g_messageNumber1 = number1;
    g_messageDuration = duration;
    g_messageNumber2 = number2;
    ++g_messageCalls;
}
WSTUB(bool, stub_SaveData,
      "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi",
      (void* data, int32 size)) {
    const uint8* bytes = static_cast<const uint8*>(data);
    g_saveBuffer.insert(g_saveBuffer.end(), bytes, bytes + size);
    return true;
}
WSTUB(bool, stub_LoadData,
      "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi",
      (void* data, int32 size)) {
    std::memcpy(data, g_loadBuffer.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
    return true;
}
__attribute__((weak)) uint8 stub_TheCamera[0x100] asm("TheCamera");
__attribute__((weak)) void* stub_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

// ---- fakes ----
struct FakeEntity {
    alignas(16) uint8 buf[0x60] = {};
    alignas(16) uint8 matrix[0x50] = {};
    alignas(16) uint8 atomic[0xA8] = {};
    CEntity* ptr() { return reinterpret_cast<CEntity*>(buf); }
    void SetPos(float x, float y, float z) {
        F<float>(buf, 0x08) = x;
        F<float>(buf, 0x0C) = y;
        F<float>(buf, 0x10) = z;
    }
    void UseMatrix(float x, float y, float z) {
        F<void*>(buf, 0x18) = matrix;
        F<float>(matrix, 0x30) = x;
        F<float>(matrix, 0x34) = y;
        F<float>(matrix, 0x38) = z;
    }
    void UseRwObject() { F<void*>(buf, 0x20) = atomic; }
    void SetModelIndex(int16 index) { F<int16>(buf, 0x32) = index; }
};

struct FakeModelInfo {
    alignas(16) uint8 buf[0x50] = {};
    void* vtable[16] = {};
    FakeModelInfo() {
        F<void*>(buf, 0) = vtable;
        vtable[10] = reinterpret_cast<void*>(&GetRwModelType);
        vtable[2] = reinterpret_cast<void*>(&AsAtomic);
        F<int32>(buf, 0x40) = 1; // rw type rpATOMIC
    }
    static int32 GetRwModelType(void* self) {
        return F<int32>(self, 0x40);
    }
    static void* AsAtomic(void* self) {
        void* other = F<void*>(self, 0x48);
        return other ? other : self;
    }
    void SetFlags(uint16 flags) { F<uint16>(buf, 0x2C) = flags; }
};

struct FakeAtomic {
    alignas(16) uint8 atomic[0xA8] = {};
    alignas(16) uint8 geometry[0xA8] = {};
    alignas(16) uint8 material[0x28] = {};
    void* materials[2] = {}; // source memakai materials[1] (disasm 0x4312DC)
    static int callbackCalls;
    static void* callbackAtomic;
    FakeAtomic() {
        F<void*>(atomic, 0x30) = geometry;
        materials[1] = material;
        F<void*>(geometry, 0x28) = materials;
        F<void*>(atomic, 0x70) = reinterpret_cast<void*>(&RenderCB);
    }
    static void* RenderCB(void* self) {
        ++callbackCalls;
        callbackAtomic = self;
        return self;
    }
    RpAtomic* ptr() { return reinterpret_cast<RpAtomic*>(atomic); }
};
int FakeAtomic::callbackCalls = 0;
void* FakeAtomic::callbackAtomic = nullptr;

static void Reset() {
    CTagManager::Init();
    g_userValue.clear();
    g_setUserCalls = g_getUserCalls = 0;
    g_messageCalls = 0;
    g_messageId.clear();
    g_saveBuffer.clear();
    g_loadBuffer.clear();
    g_loadPos = 0;
    stub_TheCamera[0x43] = 0;
}

int main() {
    // Init/AddTag/GetTagPos (simple transform and matrix paths).
    {
        Reset();
        FakeEntity a, b;
        a.SetPos(1, 2, 3);
        b.SetPos(9, 9, 9);
        b.UseMatrix(4, 5, 6);
        CTagManager::AddTag(a.ptr());
        CTagManager::AddTag(b.ptr());
        CHECK(CTagManager::ms_numTags == 2);
        CHECK(CTagManager::GetNumTags() == 2);
        CHECK(CTagManager::ms_tagDesc[0].m_alpha == 0);
        CVector& pa = CTagManager::GetTagPos(0);
        CHECK(pa.x == 1 && pa.y == 2 && pa.z == 3);
        CVector& pb = CTagManager::GetTagPos(1);
        CHECK(pb.x == 4 && pb.y == 5 && pb.z == 6);
        pb.x = 40; // reference into the matrix translation
        CHECK(F<float>(b.matrix, 0x30) == 40);
    }
    // ShutdownForRestart clears alphas + numTagged, keeps numTags.
    {
        Reset();
        FakeEntity a, b;
        CTagManager::AddTag(a.ptr());
        CTagManager::AddTag(b.ptr());
        CTagManager::SetAlpha(a.ptr(), 255);
        CHECK(CTagManager::ms_numTagged == 1);
        CTagManager::ShutdownForRestart();
        CHECK(CTagManager::ms_numTags == 2);
        CHECK(CTagManager::ms_numTagged == 0);
        CHECK(CTagManager::ms_tagDesc[0].m_alpha == 0);
        CHECK(CTagManager::GetAlpha(a.ptr()) == 0);
    }
    // IsTag: rw type 1, type bits == 6, upgrade bit clear.
    {
        FakeEntity e;
        FakeModelInfo mi;
        e.SetModelIndex(7);
        stub_modelInfoPtrs[7] = mi.buf;
        mi.SetFlags(0x3000);
        CHECK(CTagManager::IsTag(e.ptr()));
        mi.SetFlags(0x3001); // low flag bits don't matter
        CHECK(CTagManager::IsTag(e.ptr()));
        mi.SetFlags(0xB000); // upgrade bit 15 set
        CHECK(!CTagManager::IsTag(e.ptr()));
        mi.SetFlags(0x3800); // type 7 (garage door)
        CHECK(!CTagManager::IsTag(e.ptr()));
        mi.SetFlags(0x3000);
        F<int32>(mi.buf, 0x40) = 2; // not rpATOMIC
        CHECK(!CTagManager::IsTag(e.ptr()));
        // AsAtomic result is the object whose flags are tested.
        F<int32>(mi.buf, 0x40) = 1;
        FakeModelInfo other;
        other.SetFlags(0x8000);
        F<void*>(mi.buf, 0x48) = other.buf;
        CHECK(!CTagManager::IsTag(e.ptr()));
        other.SetFlags(0x0000);
        CHECK(CTagManager::IsTag(e.ptr()));
    }
    // SetAlpha crossing/message rules + threshold 228/229.
    {
        Reset();
        FakeEntity a, b;
        a.UseRwObject();
        CTagManager::AddTag(a.ptr());
        CTagManager::AddTag(b.ptr());
        CTagManager::SetAlpha(a.ptr(), 228);
        CHECK(g_userValue[a.atomic] == 228);
        CHECK(CTagManager::ms_numTagged == 0);
        CHECK(g_messageCalls == 0);
        CTagManager::SetAlpha(a.ptr(), 229); // crossing, 1 of 2
        CHECK(CTagManager::ms_numTagged == 1);
        CHECK(g_messageId == "TAG_ONE");
        CHECK(g_messageNumber1 == 1 && g_messageNumber2 == 2);
        CHECK(g_messageDuration == 5000);
        CTagManager::SetAlpha(a.ptr(), 255); // already tagged: silent
        CHECK(g_messageCalls == 1);
        CTagManager::SetAlpha(b.ptr(), 100); // no rw object, no message
        CHECK(g_messageCalls == 1);
        stub_TheCamera[0x43] = 1; // widescreen suppresses the message
        CTagManager::SetAlpha(b.ptr(), 255);
        CHECK(CTagManager::ms_numTagged == 2);
        CHECK(g_messageCalls == 1);
        stub_TheCamera[0x43] = 0;
        CTagManager::SetAlpha(b.ptr(), 0); // dropping out: silent
        CHECK(CTagManager::ms_numTagged == 1);
        CHECK(g_messageCalls == 1);
        CTagManager::SetAlpha(b.ptr(), 255); // last one: TAG_ALL
        CHECK(g_messageId == "TAG_ALL");
        CHECK(g_messageNumber1 == -1 && g_messageNumber2 == -1);
        CHECK(CTagManager::GetNumTagged() == 2);
    }
    // Duplicate AddTag: SetAlpha/GetAlpha hit the newest entry.
    {
        Reset();
        FakeEntity a;
        CTagManager::AddTag(a.ptr());
        CTagManager::AddTag(a.ptr());
        CTagManager::SetAlpha(a.ptr(), 200);
        CHECK(CTagManager::ms_tagDesc[0].m_alpha == 0);
        CHECK(CTagManager::ms_tagDesc[1].m_alpha == 200);
        CHECK(CTagManager::GetAlpha(a.ptr()) == 200);
    }
    // UpdateNumTagged / percentages, incl. stale count and 0/0.
    {
        Reset();
        CHECK(CTagManager::GetPercentageTagged() == 0);
        FakeEntity a, b, c, d;
        CTagManager::AddTag(a.ptr());
        CTagManager::AddTag(b.ptr());
        CTagManager::AddTag(c.ptr());
        CTagManager::AddTag(d.ptr());
        CTagManager::ms_tagDesc[0].m_alpha = 229;
        CTagManager::ms_tagDesc[1].m_alpha = 228;
        CTagManager::ms_tagDesc[2].m_alpha = 255;
        CHECK(CTagManager::GetPercentageTagged() == 0); // stale
        CTagManager::UpdateNumTagged();
        CHECK(CTagManager::ms_numTagged == 2);
        CHECK(CTagManager::GetPercentageTagged() == 50);
        CTagManager::ms_tagDesc[3].m_alpha = 255;
        CTagManager::UpdateNumTagged();
        CHECK(CTagManager::GetPercentageTagged() == 75);
    }
    // GetAlpha/ResetAlpha through the rw object; truncation.
    {
        Reset();
        FakeEntity a, b;
        a.UseRwObject();
        CTagManager::AddTag(a.ptr());
        CTagManager::AddTag(b.ptr());
        CTagManager::ms_tagDesc[0].m_alpha = 77;
        CTagManager::ms_tagDesc[1].m_alpha = 88;
        g_userValue[a.atomic] = 0x123;
        CHECK(CTagManager::GetAlpha(a.ptr()) == 0x23);
        CHECK(CTagManager::GetAlpha(
                  reinterpret_cast<RpAtomic*>(a.atomic)) == 0x23);
        CHECK(CTagManager::GetAlpha(b.ptr()) == 88); // no rw: desc
        CTagManager::ResetAlpha(a.ptr());
        CHECK(g_userValue[a.atomic] == 77);
        const int calls = g_setUserCalls;
        CTagManager::ResetAlpha(b.ptr()); // no rw object: no-op
        CHECK(g_setUserCalls == calls);
    }
    // SetAlphaInArea: inclusive edges, NaN position counts inside.
    {
        Reset();
        FakeEntity in, edge, out, nan;
        in.SetPos(5, 5, 0);
        in.UseRwObject();
        edge.SetPos(10, 0, 0); // right/bottom edges
        out.SetPos(10.5f, 5, 0);
        nan.SetPos(NAN, 5, 0);
        CTagManager::AddTag(in.ptr());
        CTagManager::AddTag(edge.ptr());
        CTagManager::AddTag(out.ptr());
        CTagManager::AddTag(nan.ptr());
        CRect rect(0, 10, 10, 0); // left, top, right, bottom
        CTagManager::SetAlphaInArea(rect, 255);
        CHECK(CTagManager::ms_tagDesc[0].m_alpha == 255);
        CHECK(CTagManager::ms_tagDesc[1].m_alpha == 255);
        CHECK(CTagManager::ms_tagDesc[2].m_alpha == 0);
        CHECK(CTagManager::ms_tagDesc[3].m_alpha == 255); // NaN quirk
        CHECK(g_userValue[in.atomic] == 255);
        CHECK(CTagManager::ms_numTagged == 3);
        // Percentage in area: NaN is outside here, so total is
        // in+edge = 2, both tagged.
        CHECK(CTagManager::GetPercentageTaggedInArea(rect) == 100);
        CRect empty(100, 110, 110, 100);
        CHECK(CTagManager::GetPercentageTaggedInArea(empty) == 0);
        CTagManager::SetAlphaInArea(rect, 0);
        CHECK(CTagManager::ms_numTagged == 0);
        CHECK(CTagManager::GetPercentageTaggedInArea(rect) == 0);
    }
    // GetNearestTag: 2D only, tie goes to the highest index.
    {
        Reset();
        FakeEntity a, b, c;
        a.SetPos(1, 0, 1000);
        b.SetPos(-1, 0, -1000);
        c.SetPos(0, 5, 0);
        CTagManager::AddTag(a.ptr());
        CTagManager::AddTag(b.ptr());
        CTagManager::AddTag(c.ptr());
        CHECK(CTagManager::GetNearestTag(CVector(0, 0, 0)) == b.ptr());
        CHECK(CTagManager::GetNearestTag(CVector(0, 4, 999)) == c.ptr());
        CHECK(CTagManager::GetNearestTag(CVector(2, 0, 0)) == a.ptr());
    }
    // SetupAtomic + RenderTagForPC.
    {
        Reset();
        FakeAtomic fa;
        F<void*>(fa.material, 0x10) = fa.atomic; // pipeline non-null
        F<uint32>(fa.geometry, 0x10) = 0x01;
        g_userValue[fa.atomic] = 200;
        CTagManager::SetupAtomic(fa.ptr());
        CHECK(F<void*>(fa.material, 0x10) == nullptr);
        CHECK(F<uint32>(fa.geometry, 0x10) == 0x41);
        CHECK(g_userValue[fa.atomic] == 0);

        F<uint32>(fa.material, 0x08) = 0x11223344;
        g_userValue[fa.atomic] = 255;
        FakeAtomic::callbackCalls = 0;
        const int gets = g_getUserCalls;
        CTagManager::RenderTagForPC(fa.ptr());
        CHECK(F<uint32>(fa.material, 0x08) == 0xFF223344u);
        CHECK(FakeAtomic::callbackCalls == 1);
        CHECK(FakeAtomic::callbackAtomic == fa.atomic);
        CHECK(g_getUserCalls == gets + 2); // called twice
        g_userValue[fa.atomic] = 128;      // 128*128/255 = 64
        CTagManager::RenderTagForPC(fa.ptr());
        CHECK(F<uint32>(fa.material, 0x08) == 0x40223344u);
        g_userValue[fa.atomic] = 0x1FF; // 255*511/255 = 511 -> 0xFF
        CTagManager::RenderTagForPC(fa.ptr());
        CHECK(F<uint32>(fa.material, 0x08) == 0xFF223344u);
        g_userValue[fa.atomic] = 0;
        CTagManager::RenderTagForPC(fa.ptr());
        CHECK(F<uint32>(fa.material, 0x08) == 0x00223344u);
    }
    // Save/Load roundtrip: uint32 count + one alpha byte per tag.
    {
        Reset();
        FakeEntity a, b, c;
        CTagManager::AddTag(a.ptr());
        CTagManager::AddTag(b.ptr());
        CTagManager::AddTag(c.ptr());
        CTagManager::ms_tagDesc[0].m_alpha = 10;
        CTagManager::ms_tagDesc[1].m_alpha = 229;
        CTagManager::ms_tagDesc[2].m_alpha = 255;
        CHECK(CTagManager::Save());
        CHECK(g_saveBuffer.size() == 7);
        CHECK(g_saveBuffer[0] == 3 && g_saveBuffer[1] == 0 &&
              g_saveBuffer[2] == 0 && g_saveBuffer[3] == 0);
        CHECK(g_saveBuffer[4] == 10 && g_saveBuffer[5] == 229 &&
              g_saveBuffer[6] == 255);

        g_loadBuffer = g_saveBuffer;
        Reset(); // Init: numTags/numTagged 0, alphas untouched
        g_loadBuffer = {3, 0, 0, 0, 10, 229, 255};
        CTagManager::ms_numTagged = 42;
        CHECK(CTagManager::Load());
        CHECK(CTagManager::ms_numTags == 3);
        CHECK(CTagManager::ms_tagDesc[0].m_alpha == 10);
        CHECK(CTagManager::ms_tagDesc[1].m_alpha == 229);
        CHECK(CTagManager::ms_tagDesc[2].m_alpha == 255);
        CHECK(CTagManager::ms_numTagged == 42); // not recomputed
        CHECK(g_loadPos == 7);
    }

    if (failures == 0) {
        std::printf("all tag manager tests passed\n");
        return 0;
    }
    std::printf("%d check(s) failed\n", failures);
    return 1;
}
