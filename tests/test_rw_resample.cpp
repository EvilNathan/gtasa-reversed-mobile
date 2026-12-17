// Host tests for RwResample (baresamp.cpp). No device, no game
// process. The already-reversed RwImageCreate / AllocatePixels /
// Copy / FreePixels / Destroy (baimage.cpp) get strong recording
// fakes so this TU links standalone.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Renderer/RwResample.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static std::vector<std::string> g_log;
static int g_createCalls = 0, g_allocCalls = 0;
static int g_failCreateAt = -1, g_failAllocAt = -1; // 1-based call #

RwImage* RwImageCreate(int32 width, int32 height, int32 depth) {
    g_log.push_back("create:" + std::to_string(width) + "x" +
                    std::to_string(height) + "x" +
                    std::to_string(depth));
    if (++g_createCalls == g_failCreateAt)
        return nullptr;
    RwImage* img = static_cast<RwImage*>(std::calloc(1, sizeof(RwImage)));
    img->width = width;
    img->height = height;
    img->depth = depth;
    img->stride = width * 4;
    return img;
}
RwImage* RwImageAllocatePixels(RwImage* image) {
    g_log.push_back("alloc");
    if (++g_allocCalls == g_failAllocAt)
        return nullptr;
    image->cpPixels = static_cast<uint8*>(
        std::calloc(1, static_cast<size_t>(image->stride * image->height) + 64));
    return image;
}
RwImage* RwImageCopy(RwImage* dst, const RwImage*) {
    g_log.push_back("copy");
    std::memset(dst->cpPixels, 77,
                static_cast<size_t>(dst->stride * dst->height));
    return dst;
}
RwImage* RwImageFreePixels(RwImage* image) {
    g_log.push_back("freePixels");
    std::free(image->cpPixels);
    image->cpPixels = nullptr;
    return image;
}
RwBool RwImageDestroy(RwImage* image) {
    g_log.push_back("destroy");
    std::free(image->cpPixels);
    std::free(image);
    return 1;
}

static RwImage MakeImage(int32 w, int32 h, int32 depth,
                         std::vector<uint8>& pixels) {
    RwImage img{};
    img.width = w;
    img.height = h;
    img.depth = depth;
    img.stride = w * 4;
    pixels.assign(static_cast<size_t>(w * h * 4) + 64, 0);
    img.cpPixels = pixels.data();
    return img;
}
static void SetPx(std::vector<uint8>& p, int32 stride, int x, int y,
                  uint8 r, uint8 g, uint8 b, uint8 a) {
    uint8* px = p.data() + y * stride + x * 4;
    px[0] = r; px[1] = g; px[2] = b; px[3] = a;
}
static bool Logged(const char* s) {
    for (auto& e : g_log)
        if (e == s)
            return true;
    return false;
}
static void ResetFakes() {
    g_log.clear();
    g_createCalls = g_allocCalls = 0;
    g_failCreateAt = g_failAllocAt = -1;
}

int main() {
    // Identity 2x2: span [0, 65535] hits a single pixel per axis,
    // so pixels copy exactly; flags bit 1 merges from src.
    {
        std::vector<uint8> sp, dp;
        RwImage src = MakeImage(2, 2, 32, sp);
        RwImage dst = MakeImage(2, 2, 32, dp);
        src.flags = 2;
        dst.flags = 1;
        SetPx(sp, 8, 0, 0, 10, 20, 30, 40);
        SetPx(sp, 8, 1, 0, 50, 60, 70, 80);
        SetPx(sp, 8, 0, 1, 90, 100, 110, 120);
        SetPx(sp, 8, 1, 1, 130, 140, 150, 255);
        CHECK(RwImageResample(&dst, &src) == &dst);
        CHECK(dst.flags == 3);
        CHECK(std::memcmp(dp.data(), sp.data(), 16) == 0);
    }
    // Downscale 4x1 -> 2x1 averages pixel pairs (span step-1).
    {
        std::vector<uint8> sp, dp;
        RwImage src = MakeImage(4, 1, 32, sp);
        RwImage dst = MakeImage(2, 1, 32, dp);
        SetPx(sp, 16, 0, 0, 0, 0, 0, 255);
        SetPx(sp, 16, 1, 0, 100, 100, 100, 255);
        SetPx(sp, 16, 2, 0, 200, 200, 200, 255);
        SetPx(sp, 16, 3, 0, 255, 255, 255, 255);
        RwImageResample(&dst, &src);
        CHECK(dp[0] == 50 && dp[3] == 255);
        CHECK(dp[4] >= 227 && dp[4] <= 228); // (200+255)/2 = 227.5
    }
    // Downscale 1x4 -> 1x2 averages row pairs (vertical span).
    {
        std::vector<uint8> sp, dp;
        RwImage src = MakeImage(1, 4, 32, sp);
        RwImage dst = MakeImage(1, 2, 32, dp);
        const uint8 v[4] = {0, 100, 200, 255};
        for (int y = 0; y < 4; ++y)
            SetPx(sp, 4, 0, y, v[y], v[y], v[y], 255);
        RwImageResample(&dst, &src);
        CHECK(dp[0] == 50);
        CHECK(dp[4] >= 227 && dp[4] <= 228);
    }
    // Upscale 1x1 -> 3x3 solid colour stays solid.
    {
        std::vector<uint8> sp, dp;
        RwImage src = MakeImage(1, 1, 32, sp);
        RwImage dst = MakeImage(3, 3, 32, dp);
        SetPx(sp, 4, 0, 0, 200, 30, 60, 90);
        RwImageResample(&dst, &src);
        for (int i = 0; i < 9; ++i)
            CHECK(dp[i * 4] == 200 && dp[i * 4 + 1] == 30 &&
                  dp[i * 4 + 2] == 60 && dp[i * 4 + 3] == 90);
    }
    // dst height < 1: flags still merge, pixels untouched.
    {
        std::vector<uint8> sp, dp;
        RwImage src = MakeImage(2, 2, 32, sp);
        RwImage dst = MakeImage(2, 0, 32, dp);
        src.flags = 2;
        dp[0] = 0xAB;
        CHECK(RwImageResample(&dst, &src) == &dst);
        CHECK(dst.flags == 2 && dp[0] == 0xAB);
    }
    // dst width < 1: no writes, returns dst.
    {
        std::vector<uint8> sp, dp;
        RwImage src = MakeImage(2, 2, 32, sp);
        RwImage dst = MakeImage(0, 2, 32, dp);
        dp[0] = 0xCD;
        CHECK(RwImageResample(&dst, &src) == &dst);
        CHECK(dp[0] == 0xCD);
    }
    // CreateResample, 32bpp source: no temporary image.
    {
        ResetFakes();
        std::vector<uint8> sp;
        RwImage src = MakeImage(2, 2, 32, sp);
        SetPx(sp, 8, 0, 0, 11, 22, 33, 44);
        SetPx(sp, 8, 1, 1, 55, 66, 77, 88);
        RwImage* out = RwImageCreateResample(&src, 2, 2);
        CHECK(out != nullptr && out->width == 2 && out->depth == 32);
        CHECK(g_createCalls == 1 && !Logged("copy"));
        CHECK(out->cpPixels[0] == 11 && out->cpPixels[3] == 44);
        RwImageDestroy(out);
    }
    // CreateResample, 8bpp source: temporary 32bpp copy resampled,
    // then freed + destroyed.
    {
        ResetFakes();
        std::vector<uint8> sp;
        RwImage src = MakeImage(4, 4, 8, sp);
        RwImage* out = RwImageCreateResample(&src, 2, 2);
        CHECK(out != nullptr);
        CHECK(Logged("create:2x2x32") && Logged("create:4x4x32"));
        CHECK(Logged("copy") && Logged("freePixels") &&
              Logged("destroy"));
        CHECK(out->cpPixels[0] == 77); // fake copy filled tmp
        RwImageDestroy(out);
    }
    // Failure paths.
    {
        std::vector<uint8> sp;
        RwImage src32 = MakeImage(2, 2, 32, sp);
        RwImage src8 = MakeImage(2, 2, 8, sp);

        ResetFakes();
        g_failCreateAt = 1;
        CHECK(RwImageCreateResample(&src32, 2, 2) == nullptr);
        CHECK(g_log.size() == 1);

        ResetFakes();
        g_failAllocAt = 1;
        CHECK(RwImageCreateResample(&src32, 2, 2) == nullptr);
        CHECK(Logged("destroy") && !Logged("freePixels"));

        ResetFakes();
        g_failCreateAt = 2; // temporary create fails
        CHECK(RwImageCreateResample(&src8, 2, 2) == nullptr);
        CHECK(Logged("freePixels") && Logged("destroy"));

        ResetFakes();
        g_failAllocAt = 2; // temporary allocate fails
        CHECK(RwImageCreateResample(&src8, 2, 2) == nullptr);
        int destroys = 0;
        for (auto& e : g_log)
            if (e == "destroy")
                ++destroys;
        CHECK(destroys == 2 && Logged("freePixels"));
    }

    if (failures == 0)
        std::printf("test_rw_resample: all checks passed\n");
    return failures ? 1 : 0;
}
