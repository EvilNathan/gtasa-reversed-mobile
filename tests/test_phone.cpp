// Host tests for CPhone. No device, no stubs: ctor/dtor are
// bare rets in the original (TERAMATI 0x3E3734/0x3E3738), so
// there are no external dependencies to stub. The tests pin
// the layout and the uninitialised-storage quirk.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Core/Phone.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

int main() {
    CHECK(sizeof(CPhone) == 0x50);
    CHECK(alignof(CPhone) == 4);

    // Quirk: ctor touches nothing. Placement-construct over a
    // known fill pattern and require every byte to survive —
    // including vecPosition, whose CVector member initialisers
    // must not zero it (anonymous union in Phone.h).
    alignas(CPhone) unsigned char buf[sizeof(CPhone)];
    std::memset(buf, 0xA5, sizeof(buf));
    CPhone* p = new (buf) CPhone;
    for (unsigned char byte : buf)
        CHECK(byte == 0xA5);

    // Fields are plain storage at the DWARF offsets: write and
    // read back through the members (packed pointers included).
    GxtChar msg = 0x1234;
    p->vecPosition = CVector(1.0f, 2.0f, 3.0f);
    for (int i = 0; i < 6; ++i)
        p->apMessages[i] = &msg;
    p->TimeStuffHappened = 0xDEADBEEF;
    p->pEntity = nullptr;
    p->nState = SCRIPT_RINGING_NOMESSAGE;
    p->bNearBy = true;
    CHECK(p->vecPosition.x == 1.0f && p->vecPosition.y == 2.0f &&
          p->vecPosition.z == 3.0f);
    for (int i = 0; i < 6; ++i)
        CHECK(p->apMessages[i] == &msg && *p->apMessages[i] == 0x1234);
    CHECK(p->TimeStuffHappened == 0xDEADBEEF);
    CHECK(p->pEntity == nullptr);
    CHECK(p->nState == 9);
    CHECK(p->bNearBy);

    // Quirk: dtor touches nothing either — bytes survive it.
    unsigned char before[sizeof(CPhone)];
    std::memcpy(before, buf, sizeof(buf));
    p->~CPhone();
    CHECK(std::memcmp(before, buf, sizeof(buf)) == 0);

    // Array stride matches CPhoneInfo::ms_aPhone[50] usage:
    // 50 phones occupy 50 * 0x50 bytes with no extra padding.
    CHECK(sizeof(CPhone[50]) == 50 * 0x50);

    if (failures == 0)
        std::printf("test_phone: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
