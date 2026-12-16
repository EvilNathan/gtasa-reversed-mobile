// Host tests for CBridge (reversed, NOT device-verified).
// The original functions are stubs (bare ret / return false),
// so there are no externals to stub: the tests pin that the
// no-ops really touch nothing and the queries stay false for
// every state/argument, matching the locked build.

#include "../source/game/Control/Bridge.h"

#include <cstdio>
#include <initializer_list>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

int main() {
    // Statics start zero-initialised (.bss in the original).
    CHECK(CBridge::TimeOfBridgeBecomingOperational == 0);
    CHECK(CBridge::State == 0 && CBridge::OldState == 0);
    CHECK(CBridge::OldLift == 0.0f);
    CHECK(CBridge::pLiftPart == nullptr);
    CHECK(CBridge::pLiftRoad == nullptr);
    CHECK(CBridge::pWeight == nullptr);
    CHECK(CBridge::DefaultZLiftPart == 0.0f);
    CHECK(CBridge::DefaultZLiftRoad == 0.0f);
    CHECK(CBridge::DefaultZLiftWeight == 0.0f);

    // Poison every static; the stubbed functions must neither
    // read them (queries stay false) nor write them (values
    // survive Init/Update/FindBridgeEntities untouched).
    static char fakeEntity;
    CBridge::TimeOfBridgeBecomingOperational = 123456;
    CBridge::State = 3;
    CBridge::OldState = 2;
    CBridge::OldLift = 7.5f;
    CBridge::pLiftPart =
        reinterpret_cast<CEntity*>(&fakeEntity);
    CBridge::pLiftRoad =
        reinterpret_cast<CEntity*>(&fakeEntity);
    CBridge::pWeight =
        reinterpret_cast<CEntity*>(&fakeEntity);
    CBridge::DefaultZLiftPart = 1.0f;
    CBridge::DefaultZLiftRoad = 2.0f;
    CBridge::DefaultZLiftWeight = 3.0f;

    CBridge::Init();
    CBridge::Update();
    CBridge::FindBridgeEntities();

    CHECK(CBridge::TimeOfBridgeBecomingOperational == 123456);
    CHECK(CBridge::State == 3 && CBridge::OldState == 2);
    CHECK(CBridge::OldLift == 7.5f);
    CHECK(CBridge::pLiftPart ==
          reinterpret_cast<CEntity*>(&fakeEntity));
    CHECK(CBridge::pLiftRoad ==
          reinterpret_cast<CEntity*>(&fakeEntity));
    CHECK(CBridge::pWeight ==
          reinterpret_cast<CEntity*>(&fakeEntity));
    CHECK(CBridge::DefaultZLiftPart == 1.0f);
    CHECK(CBridge::DefaultZLiftRoad == 2.0f);
    CHECK(CBridge::DefaultZLiftWeight == 3.0f);

    // Queries are false in the poisoned state, in the zero
    // state, and for every model index tried.
    CHECK(!CBridge::ShouldLightsBeFlashing());
    for (uint32 model : {0u, 1u, 1000u, 0xFFFFFFFFu})
        CHECK(!CBridge::ThisIsABridgeObjectMovingUp(model));

    CBridge::State = 0;
    CBridge::OldState = 0;
    CHECK(!CBridge::ShouldLightsBeFlashing());
    CHECK(!CBridge::ThisIsABridgeObjectMovingUp(0));

    if (failures == 0)
        std::printf("test_bridge: all checks passed\n");
    return failures ? 1 : 0;
}
