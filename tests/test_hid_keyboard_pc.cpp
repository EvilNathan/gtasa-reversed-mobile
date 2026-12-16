// Host tests for CHIDKeyboardPC (reversed, not
// device-verified). Base CHID/CHIDKeyboard are already
// reversed, so their stubs below are weak and out-of-line:
// standalone they stand in for the base, at integration the
// real definitions win and every assertion still holds on
// observable state. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs; the vptr is never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/HIDKeyboardPC.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,      \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define WEAK __attribute__((weak))

// ---- weak stubs: already-reversed base classes -------------------
static int g_baseCtorCalls, g_loadCalls;
static const char* g_baseName;
static bool g_loadArg;

WEAK CHID::CHID() {}
WEAK CHID::~CHID() {}
WEAK void CHID::InternalCacheAnalogValues(uint32) {}
WEAK void CHID::InternalDrawHelpIcon(const char*, HIDMapping, float,
                                     float, float, int32, bool) {}
WEAK CSprite2d* CHID::InternalGetHelpSprite(const char*, HIDMapping,
                                            CVector2D*, CVector2D*) {
    return nullptr;
}
WEAK bool CHID::InternalIsReleasedPositive(HIDMapping) { return false; }
WEAK bool CHID::InternalIsReleasedNegative(HIDMapping) { return false; }
WEAK bool CHID::InternalIsPressedPositive(HIDMapping) { return false; }
WEAK bool CHID::InternalIsPressedNegative(HIDMapping) { return false; }
WEAK bool CHID::InternalMappingIsAnalog(HIDMapping) { return false; }
WEAK float CHID::InternalGetMappingWeight(HIDMapping) { return 1.0f; }
WEAK void CHID::InternalFlushQueuedText() {}
WEAK void CHID::InternalRemoveQueuedText() {}
WEAK void CHID::InternalUpdate() {}

WEAK OSArray<KeyPair> CHIDKeyboard::m_KeyPairs;
WEAK CHIDKeyboard::CHIDKeyboard(const char* name)
    : m_Mappings{0, 0, nullptr}, m_nNumTextQueued(0) {
    m_Sprite.m_pTexture = nullptr;
    g_baseCtorCalls++;
    g_baseName = name;
}
WEAK CHIDKeyboard::~CHIDKeyboard() {
    std::free(m_Mappings.dataPtr);
    m_Mappings.dataPtr = nullptr;
    m_Mappings.numEntries = 0;
    m_Mappings.numAlloced = 0;
}
WEAK bool CHIDKeyboard::InternalImplements(HIDMapping) { return false; }
WEAK bool CHIDKeyboard::InternalReplaces(HIDMapping) { return false; }
WEAK bool CHIDKeyboard::InternalIsDoubleTapped(HIDMapping) {
    return false;
}
WEAK bool CHIDKeyboard::InternalIsJustPressed(HIDMapping) {
    return false;
}
WEAK bool CHIDKeyboard::InternalIsPressed(HIDMapping, float*) {
    return false;
}
WEAK bool CHIDKeyboard::InternalIsReleased(HIDMapping) { return false; }
WEAK HIDInputType CHIDKeyboard::InternalGetInputType() {
    return HID_INPUT_TYPE_KEYBOARD;
}
WEAK void CHIDKeyboard::InternalCacheAnalogValues(uint32) {}
WEAK void CHIDKeyboard::InternalDrawHelpIcon(const char*, HIDMapping,
                                             float, float, float,
                                             int32, bool) {}
WEAK CSprite2d* CHIDKeyboard::InternalGetHelpSprite(const char*,
                                                    HIDMapping,
                                                    CVector2D*,
                                                    CVector2D*) {
    return nullptr;
}
WEAK float CHIDKeyboard::InternalGetMappingWeight(HIDMapping) {
    return 1.0f;
}
WEAK void CHIDKeyboard::InternalFlushQueuedText() {}
WEAK void CHIDKeyboard::InternalRemoveQueuedText() {}
WEAK void CHIDKeyboard::DoDefaultMappings() {}
WEAK void CHIDKeyboard::AddMapping(OSKeyboardKey key,
                                   HIDMapping mapping, bool negate,
                                   MouseButtons mouse) {
    if (m_Mappings.numAlloced < m_Mappings.numEntries + 1) {
        uint32 alloc = m_Mappings.numAlloced
                           ? m_Mappings.numAlloced * 2
                           : 16;
        KeyboardButtonMapping* data =
            static_cast<KeyboardButtonMapping*>(
                std::malloc(alloc * sizeof(*data)));
        if (m_Mappings.dataPtr) {
            std::memcpy(data, m_Mappings.dataPtr,
                        m_Mappings.numEntries * sizeof(*data));
            std::free(m_Mappings.dataPtr);
        }
        m_Mappings.numAlloced = alloc;
        m_Mappings.dataPtr = data;
    }
    KeyboardButtonMapping& e =
        m_Mappings.dataPtr[m_Mappings.numEntries++];
    e.key = key;
    e.mapping = mapping;
    e.bNegate = negate;
    e.MouseButton = mouse;
    e.fLastReleaseTime = 0.0f;
}
WEAK bool CHIDKeyboard::LoadMappingsFromDisk(bool myDocuments) {
    g_loadCalls++;
    g_loadArg = myDocuments;
    return false;
}

// ---- expected default table (key, mapping, negate, mouse) --------
// Numeric values read from the DoDefaultMappings disassembly.
static const int32 kExpected[96][4] = {
    {54,2,0,-1},{29,8,0,-1},{100,1,0,0},{68,3,0,-1},
    {43,6,0,-1},{27,5,0,-1},{100,9,0,3},{100,10,0,4},
    {17,12,0,-1},{18,13,0,-1},{100,13,0,2},{66,14,0,-1},
    {15,16,0,-1},{16,15,0,-1},{100,15,0,1},{100,7,0,1},
    {57,4,0,-1},{58,11,0,-1},{100,18,0,2},{28,19,0,-1},
    {30,20,0,-1},{68,21,0,-1},{31,22,0,-1},{31,23,0,-1},
    {57,32,0,-1},{30,33,0,-1},{100,34,0,3},{100,35,0,4},
    {28,36,0,-1},{31,37,0,-1},{42,24,1,-1},{44,24,0,-1},
    {42,26,0,-1},{44,27,0,-1},{42,30,1,-1},{44,30,0,-1},
    {43,31,0,-1},{29,31,1,-1},{30,40,0,-1},{68,41,0,-1},
    {53,41,0,-1},{30,42,0,-1},{31,43,0,-1},{30,44,0,-1},
    {31,45,0,-1},{79,46,0,-1},{80,47,0,-1},{81,48,0,-1},
    {82,49,0,-1},{30,50,0,-1},{30,51,0,-1},{30,52,0,-1},
    {56,53,0,-1},{57,54,0,-1},{55,55,0,-1},{68,56,0,-1},
    {53,56,0,-1},{0,57,0,-1},{31,58,0,-1},{31,59,0,-1},
    {43,60,0,-1},{80,60,0,-1},{29,61,0,-1},{79,61,0,-1},
    {42,62,0,-1},{81,62,0,-1},{44,63,0,-1},{82,63,0,-1},
    {68,64,0,-1},{53,64,0,-1},{0,65,0,-1},{26,65,0,-1},
    {30,71,0,-1},{55,72,0,-1},{57,73,0,-1},{29,74,0,-1},
    {44,75,0,-1},{42,76,0,-1},{43,77,0,-1},{57,78,0,-1},
    {55,79,0,-1},{57,83,0,-1},{55,84,0,-1},{54,85,0,-1},
    {65,85,0,-1},{100,86,0,0},{100,87,0,1},{30,88,0,-1},
    {28,89,0,-1},{81,90,0,-1},{82,91,0,-1},{79,92,0,-1},
    {80,93,0,-1},{42,100,0,-1},{44,101,0,-1},{31,103,0,-1},
};

static void CheckCell(CHIDKeyboardPC& pc, HIDMapping mapping,
                      int32 col, int32 row) {
    const float c = 0.33333f;
    CRect uv = pc.FindUVsFromMapping("ignored", mapping, true);
    CHECK(uv.left == col * c);
    CHECK(uv.top == (row + 1) * c);
    CHECK(uv.right == (col + 1) * c);
    CHECK(uv.bottom == row * c);
}

int main() {
    // Ctor: base, 96 defaults, then LoadMappingsFromDisk(true)
    // (the load is only observable through the weak stub).
    CHIDKeyboardPC* pc = new CHIDKeyboardPC(nullptr);
    if (g_baseCtorCalls > 0)
        CHECK(g_baseName == nullptr);
    CHECK(g_loadCalls == 0 || (g_loadCalls == 1 && g_loadArg));
    CHECK(pc->m_Mappings.numEntries == 96);
    for (uint32 i = 0; i < 96 && i < pc->m_Mappings.numEntries;
         i++) {
        const KeyboardButtonMapping& e = pc->m_Mappings.dataPtr[i];
        CHECK(e.key == kExpected[i][0]);
        CHECK(e.mapping == kExpected[i][1]);
        CHECK(e.bNegate == (kExpected[i][2] != 0));
        CHECK(e.MouseButton == kExpected[i][3]);
    }
    CHECK(pc->InternalGetInputType() == HID_INPUT_TYPE_KEYBOARD);

    // UV cells from the default table.
    CheckCell(*pc, HID_MAPPING_ATTACK, 1, 0);        // LMB
    CheckCell(*pc, HID_MAPPING_NEXT_WEAPON, 2, 0);   // RMB last
    CheckCell(*pc, HID_MAPPING_RADIO_NEXT_STATION, 0, 1); // MMB
    CheckCell(*pc, HID_MAPPING_CAMERA_CLOSER, 1, 1); // wheel fwd
    CheckCell(*pc, HID_MAPPING_CAMERA_FARTHER, 1, 1); // wheel back
    CheckCell(*pc, HID_MAPPING_PREV_WEAPON, 0, 0);   // keyboard only
    CheckCell(*pc, HID_MAPPING_ENTER_CAR, 0, 0);     // keyboard only
    CheckCell(*pc, HID_MAPPING_KISS, 0, 0);          // keyboard only

    // DoDefaultMappings resets the count, never appends.
    CHIDKeyboard* base = pc;
    base->DoDefaultMappings(); // virtual dispatch to PC
    CHECK(pc->m_Mappings.numEntries == 96);
    CHECK(pc->m_Mappings.dataPtr[0].key == KK_LEFTSHIFT);
    CHECK(pc->m_Mappings.dataPtr[95].mapping == HID_MAPPING_KISS);

    // FindUVs quirks on a hand-built list.
    pc->m_Mappings.numEntries = 0;
    CheckCell(*pc, HID_MAPPING_ATTACK, 0, 0); // empty: default cell
    pc->AddMapping(KK_MAX, HID_MAPPING_ATTACK, false,
                   LEFT_MOUSE_BUTTON);
    pc->AddMapping(KK_MAX, HID_MAPPING_ATTACK, false,
                   RIGHT_MOUSE_BUTTON);
    CheckCell(*pc, HID_MAPPING_ATTACK, 2, 0); // last match wins
    pc->AddMapping(KK_A, HID_MAPPING_ATTACK, false,
                   static_cast<MouseButtons>(-1));
    CheckCell(*pc, HID_MAPPING_ATTACK, 2, 0); // -1 never updates
    pc->AddMapping(KK_MAX, HID_MAPPING_SPRINT, false,
                   MIDDLE_MOUSE_BUTTON);
    pc->AddMapping(KK_MAX, HID_MAPPING_SPRINT, false,
                   static_cast<MouseButtons>(5));
    CheckCell(*pc, HID_MAPPING_SPRINT, 0, 1); // 5 never updates
    CheckCell(*pc, HID_MAPPING_ATTACK, 2, 0); // other mapping ignored
    CRect a = pc->FindUVsFromMapping(nullptr, HID_MAPPING_ATTACK,
                                     false);
    CRect b = base->FindUVsFromMapping("x", HID_MAPPING_ATTACK,
                                       true);
    CHECK(a.left == b.left && a.top == b.top &&
          a.right == b.right && a.bottom == b.bottom);

    delete pc; // D0: base dtor + operator delete
    {
        CHIDKeyboardPC stackPc(nullptr);
        CHECK(stackPc.m_Mappings.numEntries == 96);
    }
    std::printf("%s (%d failures)\n",
                failures ? "FAIL" : "PASS", failures);
    return failures ? 1 : 0;
}
