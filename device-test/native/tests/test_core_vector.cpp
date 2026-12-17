// Differential A/B: CVector (seed case proving the harness).
#include "../framework.h"

namespace {
struct Vec { float x, y, z; };
using NormaliseFn = void (*)(Vec*);
using NormaliseAndMagFn = float (*)(Vec*);
} // namespace

DT_TEST(core, vector_normalise,
        "_ZN7CVector9NormaliseEv",
        "_ZN7CVector15NormaliseAndMagEv") {
    NormaliseFn oN, rN;
    NormaliseAndMagFn oM, rM;
    if (!c.pair("_ZN7CVector9NormaliseEv", oN, rN)) return;
    if (!c.pair("_ZN7CVector15NormaliseAndMagEv", oM, rM)) return;
    Vec cases[] = {{0,0,0},{1,0,0},{3,4,0},{-1,-2,-3},{1e-30f,0,0},{1e30f,1e30f,0},{0,0,-5}};
    for (auto v : cases) {
        Vec a = v, b = v;
        oN(&a); rN(&b);
        c.expectMem(&a, &b, sizeof(Vec), "Normalise edge");
        Vec d = v, e = v;
        float ma = oM(&d), mb = rM(&e);
        c.expectF32(ma, mb, "NormaliseAndMag mag edge");
        c.expectMem(&d, &e, sizeof(Vec), "NormaliseAndMag vec edge");
    }
    for (int i = 0; i < 2000; ++i) {
        Vec v{c.frand(), c.frand(), c.frand()};
        Vec a = v, b = v;
        oN(&a); rN(&b);
        c.expectMem(&a, &b, sizeof(Vec), "Normalise random");
        Vec d = v, e = v;
        c.expectF32(oM(&d), rM(&e), "NormaliseAndMag mag random");
        c.expectMem(&d, &e, sizeof(Vec), "NormaliseAndMag vec random");
    }
}
