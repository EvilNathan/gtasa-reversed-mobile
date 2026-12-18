// Host test for CEvent (reversed, not verified).
#include "../source/game/Events/Event.h"

#include "../source/game/Core/Pools.h"
#include "../source/game/Core/Vector.h"

#include <cmath>
#include <cstdio>
#include <cstring>

// CPools::ms_pEventPool is already reversed (Core/Pools.cpp), so
// this stub is weak and out-of-line: the real definition wins
// when linked together. No other externals are needed.
__attribute__((weak)) CEventPool* CPools::ms_pEventPool = nullptr;

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

class TestEvent : public CEvent {
public:
    char pad[0x28 - sizeof(CEvent)];
    CVector m_pos; // 0x28, as read by GetSoundLevel type 62
    int32 type = 1;
    int32 priority = 10;
    int32 lifeTime = 100;
    float local = 50.0f;
    CEntity* source = nullptr;
    mutable int localCalls = 0;

    int32 GetEventType() const override { return type; }
    int32 GetEventPriority() const override { return priority; }
    int32 GetLifeTime() const override { return lifeTime; }
    CEvent* Clone() const override { return nullptr; }
    float GetLocalSoundLevel() const override {
        ++localCalls;
        return local;
    }
    CEntity* GetSourceEntity() const override { return source; }
};

int main() {
    TestEvent e;
    CHECK(e.m_iAccumulatedTime == 0);
    CHECK(e.m_bIsPersistent == false);

    // Base defaults (through the base interface where overridden).
    CHECK(e.AffectsPed(nullptr) == true);
    CHECK(e.AffectsPedGroup(nullptr) == true);
    CHECK(e.IsCriminalEvent() == false);
    e.ReportCriminalEvent(nullptr); // no-op, must not crash
    CHECK(e.HasEditableResponse() == false);
    CHECK(e.DoInformVehicleOccupants(nullptr) == false);
    CHECK(e.CanBeInterruptedBySameEvent() == false);
    const CEvent& base = e;
    // GetLocalSoundLevel/GetSourceEntity base bodies are shadowed
    // by TestEvent; call them qualified.
    CHECK(e.CEvent::GetLocalSoundLevel() == 0.0f);
    CHECK(e.CEvent::GetSourceEntity() == nullptr);
    (void)base;

    // TakesPriorityOver: >= (equal takes priority).
    TestEvent other;
    other.priority = 10;
    CHECK(e.TakesPriorityOver(other) == true);
    other.priority = 11;
    CHECK(e.TakesPriorityOver(other) == false);
    other.priority = 9;
    CHECK(e.TakesPriorityOver(other) == true);

    // IsValid: persistent always; else accumulated <= lifeTime.
    e.m_iAccumulatedTime = 100;
    CHECK(e.IsValid(nullptr) == true);
    e.m_iAccumulatedTime = 101;
    CHECK(e.IsValid(nullptr) == false);
    e.m_bIsPersistent = true;
    CHECK(e.IsValid(nullptr) == true);
    e.m_bIsPersistent = false;
    e.m_iAccumulatedTime = 0;

    // CalcSoundLevelIncrement.
    CHECK(CEvent::CalcSoundLevelIncrement(50.0f, 0.0f) == 0.0f);
    CHECK(CEvent::CalcSoundLevelIncrement(0.0f, 30.0f) == 30.0f);
    // Equal levels: 10*log10(2) ~= 3.0103.
    CHECK(Near(CEvent::CalcSoundLevelIncrement(50.0f, 50.0f),
               3.0103f));

    // GetSoundLevel: entity != source -> 0 (cmp/b.ne at
    // 0x44146C); source == entity falls through to the
    // distance path (dist 0 clamps to 1: 50 - 0.01).
    alignas(8) char entityBuf[0x20] = {};
    CEntity* entity = reinterpret_cast<CEntity*>(entityBuf);
    e.source = nullptr;
    CHECK(e.GetSoundLevel(entity, CVector(0, 0, 0)) == 0.0f);
    e.source = entity;
    CHECK(Near(e.GetSoundLevel(entity, CVector(0, 0, 0)),
               50.0f - 0.01f));
    e.source = nullptr;
    e.local = 0.0f;
    CHECK(e.GetSoundLevel(nullptr, CVector(0, 0, 0)) == 0.0f);
    e.local = 50.0f;

    // No source: dist 1000 -> 50 - 10*log10(1e6) - 10 = -20.
    e.localCalls = 0;
    CHECK(Near(e.GetSoundLevel(nullptr, CVector(0, 0, 0)), -20.0f));
    CHECK(e.localCalls == 2); // called twice (quirk)

    // Source without matrix: translate at +0x08.
    CVector translate(3.0f, 4.0f, 0.0f); // dist 5 from origin
    std::memcpy(entityBuf + 0x08, &translate, sizeof(translate));
    e.source = entity;
    const float expect5 =
        50.0f - 10.0f * std::log10(25.0f) - 0.05f;
    CHECK(Near(e.GetSoundLevel(nullptr, CVector(0, 0, 0)), expect5));

    // Source with matrix: translation at matrix+0x30 wins.
    alignas(8) char matrixBuf[0x40] = {};
    CVector matPos(0.0f, 0.0f, 10.0f); // dist 10
    std::memcpy(matrixBuf + 0x30, &matPos, sizeof(matPos));
    char* matPtr = matrixBuf;
    std::memcpy(entityBuf + 0x18, &matPtr, sizeof(matPtr));
    const float expect10 =
        50.0f - 10.0f * std::log10(100.0f) - 0.1f;
    CHECK(Near(e.GetSoundLevel(nullptr, CVector(0, 0, 0)), expect10));
    e.source = nullptr;

    // Type 62: position at this+0x28; dist clamped to >= 1.
    e.type = 62;
    e.m_pos = CVector(0.0f, 0.0f, 0.0f);
    CHECK(Near(e.GetSoundLevel(nullptr, CVector(0, 0, 0)),
               50.0f - 0.01f)); // dist 1: -10*log10(1) - 1/100
    e.m_pos = CVector(6.0f, 8.0f, 0.0f); // dist 10
    CHECK(Near(e.GetSoundLevel(nullptr, CVector(0, 0, 0)), expect10));
    e.type = 1;

    // Pool operator new/delete on a fake 4-slot pool.
    alignas(8) static char storage[4 * 0x58];
    static uint8 flags[4];
    static CEventPool pool;
    pool.m_aStorage =
        reinterpret_cast<CEventPool::StorageType*>(storage);
    pool.m_aFlags = flags;
    pool.m_nSize = 4;
    pool.m_nFreeIndex = 0;
    for (int i = 0; i < 4; ++i)
        flags[i] = 0x80; // free, generation 0
    CPools::ms_pEventPool = &pool;

    // Scan starts after m_nFreeIndex: first slot taken is 1.
    void* p1 = CEvent::operator new(sizeof(TestEvent));
    CHECK(p1 == storage + 1 * 0x58);
    CHECK(flags[1] == 1); // taken, generation bumped to 1
    void* p2 = CEvent::operator new(1); // size ignored
    CHECK(p2 == storage + 2 * 0x58);
    void* p3 = CEvent::operator new(1);
    CHECK(p3 == storage + 3 * 0x58);
    void* p0 = CEvent::operator new(1); // wraps to slot 0
    CHECK(p0 == storage);
    CHECK(CEvent::operator new(1) == nullptr); // full

    // Delete frees the slot; generation is preserved under the
    // free bit. m_nFreeIndex only rewinds when it is past the
    // freed index — the failed full-pool scan left it at 0, so
    // it stays 0 here (quirk TERAMATI).
    CEvent::operator delete(p2);
    CHECK(flags[2] == (0x80 | 1));
    CHECK(pool.m_nFreeIndex == 0);
    void* p2b = CEvent::operator new(1);
    CHECK(p2b == storage + 2 * 0x58);
    CHECK(flags[2] == 2); // generation bumped again
    CPools::ms_pEventPool = nullptr;

    if (failures == 0)
        std::printf("test_event: all checks passed\n");
    return failures ? 1 : 0;
}
