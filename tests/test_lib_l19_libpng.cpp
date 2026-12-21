// Host tests for L19_libpng (pngrtran.c + pngtrans.c).
// Externals from other libpng chunks are stubbed here only.
// png_error throws to model its noreturn contract (as in L15/L16/L20);
// the errors vector now only records png_fixed_error.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "../source/library/libpng/L19PngRtran.h"

using namespace l19;

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- stub state ----
static std::vector<std::string> warnings, errors, app_warnings, app_errors;
struct PngError {
    std::string message;
};
static uint8_t gamma_identity[256];
static uint16_t* gamma16_storage[256];
static uint16_t gamma16_rows[256][256];

extern "C" {
void png_warning(Png*, const char* m) { warnings.emplace_back(m); }
[[noreturn]] void png_error(Png*, const char* m) { throw PngError{m}; }
void png_app_warning(Png*, const char* m) { app_warnings.emplace_back(m); }
void png_app_error(Png*, const char* m) { app_errors.emplace_back(m); }
int32_t png_fixed(Png*, double d, const char*) {
    if (d > 0 && d < 128)
        d *= 100000.0;
    return static_cast<int32_t>(std::floor(d + 0.5));
}
void png_fixed_error(Png*, const char* m) { errors.emplace_back(m); }
int32_t png_reciprocal(int32_t a) {
    return a == 0 ? 0 : static_cast<int32_t>(10000000000LL / a);
}
int32_t png_reciprocal2(int32_t a, int32_t b) {
    return (a == 0 || b == 0)
               ? 0
               : static_cast<int32_t>(10000000000LL / a * 100000 / b);
}
int32_t png_gamma_significant(int32_t a) { return a != 0 && a != 100000; }
int32_t png_muldiv(int32_t* res, int32_t a, int32_t b, int32_t c) {
    *res = static_cast<int32_t>(static_cast<int64_t>(a) * b / c);
    return 1;
}
void png_colorspace_set_rgb_coefficients(Png*) {}
void png_build_gamma_table(Png* png, int) {
    png->gamma_table = gamma_identity;
    png->gamma_from_1 = gamma_identity;
    png->gamma_to_1 = gamma_identity;
    png->gamma_16_table = gamma16_storage;
    png->gamma_16_from_1 = gamma16_storage;
    png->gamma_16_to_1 = gamma16_storage;
    png->gamma_shift = 0;
}
int32_t png_gamma_correct(Png*, int v, int32_t) { return v; }
int32_t png_gamma_8bit_correct(int v, int32_t) { return v; }
void* png_malloc(Png*, std::size_t n) { return std::malloc(n ? n : 1); }
void* png_calloc(Png*, std::size_t n) { return std::calloc(1, n ? n : 1); }
void* png_malloc_warn(Png*, std::size_t n) { return std::malloc(n ? n : 1); }
void png_free(Png*, void* p) { std::free(p); }
}

static std::unique_ptr<Png> make_png() {
    auto p = std::make_unique<Png>();
    std::memset(p.get(), 0, sizeof(Png));
    return p;
}
static RowInfo make_row(uint32_t width, std::size_t rowbytes, int ct, int bd,
                        int channels) {
    RowInfo r{};
    r.width = width;
    r.rowbytes = rowbytes;
    r.color_type = static_cast<uint8_t>(ct);
    r.bit_depth = static_cast<uint8_t>(bd);
    r.channels = static_cast<uint8_t>(channels);
    r.pixel_depth = static_cast<uint8_t>(bd * channels);
    return r;
}

int main() {
    for (int i = 0; i < 256; ++i) {
        gamma_identity[i] = static_cast<uint8_t>(i);
        gamma16_storage[i] = gamma16_rows[i];
        for (int j = 0; j < 256; ++j)
            gamma16_rows[i][j] = static_cast<uint16_t>((j << 8) | i);
    }

    // crc action mapping
    {
        auto p = make_png();
        png_set_crc_action(p.get(), 3, 1);
        CHECK((p->flags & 0xf00) == 0x600);
        png_set_crc_action(p.get(), 5, 5);
        CHECK((p->flags & 0xf00) == 0x600);
        png_set_crc_action(p.get(), 2, 99);
        CHECK((p->flags & 0xf00) == 0);
        CHECK(!warnings.empty());
        png_set_crc_action(nullptr, 1, 1);
    }
    // background fixed / double
    {
        auto p = make_png();
        Color16 bg{0, 10, 20, 30, 40};
        png_set_background_fixed(p.get(), &bg, 1, 1, 45455);
        CHECK(p->background.red == 10 && p->background_gamma == 45455);
        CHECK(p->background_gamma_type == 1);
        CHECK((p->transformations & 0x40180) == 0x40180);
        CHECK(p->flags & 0x4000);
        auto q = make_png();
        png_set_background(q.get(), &bg, 2, 0, 0.45455);
        CHECK(q->background_gamma == 45455);
        CHECK((q->transformations & 0x100) == 0);
        auto r = make_png();
        png_set_background_fixed(r.get(), &bg, 0, 0, 1);
        CHECK(r->transformations == 0); // warning path
    }
    // simple setters + app-error gate
    {
        auto p = make_png();
        png_set_expand(p.get());
        png_set_strip_16(p.get());
        png_set_gray_to_rgb(p.get());
        CHECK(p->transformations == (0x02001000u | 0x400u | 0x5000u));
        p->flags |= 0x40;
        std::size_t before = app_errors.size();
        png_set_scale_16(p.get());
        CHECK(app_errors.size() == before + 1);
        CHECK(!(p->transformations & 0x4000000u));
    }
    // alpha mode
    {
        auto p = make_png();
        png_set_alpha_mode_fixed(p.get(), 2, -1);
        CHECK(p->screen_gamma == 220000);
        CHECK(p->colorspace.gamma == 10000000000LL / 220000);
        CHECK(p->flags & 0x2000);
        CHECK(p->transformations & 0x80);
        CHECK(p->background_gamma_type == 2);
        auto q = make_png();
        png_set_alpha_mode(q.get(), 0, 2.2);
        CHECK(q->screen_gamma == 220000);
        CHECK(!(q->transformations & 0x80));
        auto r = make_png();
        bool threw = false;
        try {
            png_set_alpha_mode_fixed(r.get(), 9, 100000);
        } catch (const PngError& e) {
            threw = e.message == "invalid alpha mode";
        }
        CHECK(threw);
    }
    // gamma
    {
        auto p = make_png();
        png_set_gamma_fixed(p.get(), -1, -2);
        CHECK(p->screen_gamma == 220000);
        CHECK(p->colorspace.gamma == 65909);
        CHECK(p->flags & 0x5000);
        auto q = make_png();
        png_set_gamma(q.get(), 2.2, 0.45455);
        CHECK(q->screen_gamma == 220000 && q->colorspace.gamma == 45455);
        auto r = make_png();
        bool threw = false;
        try {
            png_set_gamma_fixed(r.get(), 100000, 0);
        } catch (const PngError& e) {
            threw = e.message == "invalid file gamma in png_set_gamma";
        }
        CHECK(threw);
    }
    // rgb to gray coefficients
    {
        auto p = make_png();
        p->mode = 1;
        p->color_type = 3;
        png_set_rgb_to_gray_fixed(p.get(), 1, 21260, 71520);
        CHECK(p->transformations & 0x600000);
        CHECK(p->transformations & 0x1000);
        CHECK(p->rgb_to_gray_red_coeff == (21260u << 15) / 100000u);
        CHECK(p->rgb_to_gray_coefficients_set == 1);
        auto q = make_png();
        q->mode = 1;
        png_set_rgb_to_gray(q.get(), 3, -1.0, -1.0);
        CHECK(q->rgb_to_gray_red_coeff == 0x1b38);
        CHECK(q->rgb_to_gray_green_coeff == 0x5b8a);
        CHECK(q->rgb_to_gray_coefficients_set == 0);
    }
    // quantize: histogram path
    {
        auto p = make_png();
        Color pal[4] = {{0, 0, 0}, {255, 0, 0}, {0, 255, 0}, {0, 0, 255}};
        uint16_t hist[4] = {10, 1, 5, 2};
        png_set_quantize(p.get(), pal, 4, 2, hist, 0);
        CHECK(p->num_palette == 2);
        CHECK(p->palette == pal);
        CHECK(p->quantize_index != nullptr);
        for (int i = 0; i < 4; ++i)
            CHECK(p->quantize_index[i] < 2);
        std::free(p->quantize_index);
    }
    // quantize: full lookup
    {
        auto p = make_png();
        Color pal[2] = {{0, 0, 0}, {255, 255, 255}};
        png_set_quantize(p.get(), pal, 2, 2, nullptr, 1);
        CHECK(p->palette_lookup != nullptr);
        CHECK(p->palette_lookup[0] == 0);
        CHECK(p->palette_lookup[(31 << 10) | (31 << 5) | 31] == 1);
        std::free(p->palette_lookup);
    }
    // quantize: merge path (no histogram)
    {
        auto p = make_png();
        Color pal[4] = {{0, 0, 0}, {10, 0, 0}, {200, 200, 200}, {210, 200, 200}};
        png_set_quantize(p.get(), pal, 4, 2, nullptr, 0);
        CHECK(p->num_palette == 2);
        CHECK(p->index_to_palette == nullptr);
        CHECK(p->palette_to_index == nullptr);
        for (int i = 0; i < 4; ++i)
            CHECK(p->quantize_index[i] < 2);
        std::free(p->quantize_index);
    }
    // pngtrans setters
    {
        auto p = make_png();
        p->bit_depth = 16;
        png_set_bgr(p.get());
        png_set_swap(p.get());
        png_set_swap_alpha(p.get());
        png_set_invert_alpha(p.get());
        png_set_invert_mono(p.get());
        CHECK(p->transformations ==
              (0x1u | 0x10u | 0x20000u | 0x80000u | 0x20u));
        p->bit_depth = 4;
        png_set_packing(p.get());
        png_set_packswap(p.get());
        CHECK(p->usr_bit_depth == 8);
        CHECK(p->transformations & 0x10004u);
        Color8 sig{5, 6, 5, 4, 8};
        png_set_shift(p.get(), &sig);
        CHECK(p->shift.green == 6 && (p->transformations & 0x8));
        CHECK(png_set_interlace_handling(nullptr) == 1);
        CHECK(png_set_interlace_handling(p.get()) == 1);
        p->interlaced = 1;
        CHECK(png_set_interlace_handling(p.get()) == 7);
        CHECK(p->transformations & 0x2);
    }
    // filler / add alpha
    {
        auto p = make_png();
        p->color_type = 2;
        png_set_add_alpha(p.get(), 0xff, 1);
        CHECK(p->usr_channels == 4);
        CHECK((p->transformations & 0x1008000u) == 0x1008000u);
        CHECK(p->flags & 0x80);
        auto q = make_png();
        q->mode = 0x8000;
        png_set_filler(q.get(), 0x1234, 0);
        CHECK(q->filler == 0x1234);
        CHECK(!(q->flags & 0x80));
    }
    // user transform info / getters
    {
        auto p = make_png();
        int marker = 0;
        png_set_user_transform_info(p.get(), &marker, 8, 3);
        CHECK(png_get_user_transform_ptr(p.get()) == &marker);
        CHECK(p->user_transform_depth == 8 && p->user_transform_channels == 3);
        p->row_number = 42;
        p->pass = 3;
        CHECK(png_get_current_row_number(p.get()) == 42);
        CHECK(png_get_current_pass_number(p.get()) == 3);
        CHECK(png_get_current_row_number(nullptr) == -1);
        CHECK(png_get_current_pass_number(nullptr) == 8);
        png_set_read_user_transform_fn(p.get(), nullptr);
        CHECK(p->transformations & 0x100000);
    }
    // do_invert / swap / packswap / bgr
    {
        uint8_t row[] = {0x0f, 0xaa, 0xf0, 0x55};
        RowInfo r = make_row(2, 4, 4, 8, 2);
        png_do_invert(&r, row);
        CHECK(row[0] == 0xf0 && row[1] == 0xaa && row[2] == 0x0f);
        uint8_t row2[] = {1, 2, 3, 4};
        RowInfo r2 = make_row(2, 4, 0, 16, 1);
        png_do_swap(&r2, row2);
        CHECK(row2[0] == 2 && row2[1] == 1 && row2[2] == 4 && row2[3] == 3);
        uint8_t row3[] = {0x1b, 0xe4};
        RowInfo r3 = make_row(8, 2, 3, 1, 1);
        png_do_packswap(&r3, row3);
        CHECK(row3[0] == 0xd8 && row3[1] == 0x27);
        uint8_t row4[] = {1, 2, 3, 4, 5, 6, 7, 8};
        RowInfo r4 = make_row(2, 8, 6, 8, 4);
        png_do_bgr(&r4, row4);
        CHECK(row4[0] == 3 && row4[2] == 1 && row4[4] == 7 && row4[6] == 5);
    }
    // strip channel: 16-bit strip last, 8-bit strip first, and the
    // literal 8-bit strip-last offset quirk.
    {
        uint8_t row[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        RowInfo r = make_row(2, 12, 6, 16, 4);
        png_do_strip_channel(&r, row, 0);
        CHECK(r.channels == 3 && r.color_type == 2 && r.rowbytes == 12);
        CHECK(row[6] == 8 && row[7] == 9 && row[8] == 10 && row[9] == 11);
        uint8_t row2[] = {9, 1, 2, 3, 8, 4, 5, 6};
        RowInfo r2 = make_row(2, 8, 6, 8, 4);
        png_do_strip_channel(&r2, row2, 1);
        CHECK(row2[0] == 1 && row2[1] == 2 && row2[2] == 3 && row2[3] == 4);
        uint8_t row3[] = {1, 2, 3, 9, 4, 5, 6, 8};
        RowInfo r3 = make_row(2, 8, 6, 8, 4);
        png_do_strip_channel(&r3, row3, 0);
        // Strip-last: second pixel from bytes 4,5,6 (csinc decode).
        CHECK(row3[0] == 1 && row3[3] == 4 && row3[4] == 5 && row3[5] == 6);
        CHECK(r3.rowbytes == 6);
    }
    // check palette indexes (row_buf[0] is filter byte)
    {
        auto p = make_png();
        uint8_t buf[] = {0, 0x12, 0x34};
        p->row_buf = buf;
        p->num_palette = 4;
        p->num_palette_max = 0;
        RowInfo r = make_row(4, 2, 3, 4, 1);
        png_do_check_palette_indexes(p.get(), &r);
        CHECK(p->num_palette_max == 4);
    }
    // expand gray / rgb
    {
        uint8_t row[16] = {0x1b, 0, 0, 0, 0, 0, 0, 0};
        RowInfo r = make_row(4, 1, 0, 2, 1);
        Color16 trans{0, 0, 0, 0, 1};
        png_do_expand(&r, row, &trans);
        CHECK(r.color_type == 4 && r.bit_depth == 8 && r.rowbytes == 8);
        CHECK(row[0] == 0 && row[1] == 255);       // 0 != trans
        CHECK(row[2] == 0x55 && row[3] == 0);      // 1 == trans
        CHECK(row[4] == 0xaa && row[6] == 0xff);
        uint8_t row2[16] = {255, 0, 0, 0, 255, 0};
        RowInfo r2 = make_row(2, 6, 2, 8, 3);
        Color16 trans2{0, 255, 0, 0, 0};
        png_do_expand(&r2, row2, &trans2);
        CHECK(r2.color_type == 6 && row2[3] == 0 && row2[7] == 255);
    }
    // gray to rgb
    {
        uint8_t row[16] = {10, 200, 20, 100};
        RowInfo r = make_row(2, 4, 4, 8, 2);
        png_do_gray_to_rgb(&r, row);
        CHECK(r.color_type == 6 && r.channels == 4 && r.rowbytes == 8);
        CHECK(row[0] == 10 && row[1] == 10 && row[2] == 10 && row[3] == 200);
        CHECK(row[4] == 20 && row[7] == 100);
    }
    // read_transform_info channels: color type 2 -> 3 channels
    {
        auto p = make_png();
        Info info{};
        info.width = 10;
        info.color_type = 2;
        info.bit_depth = 8;
        png_read_transform_info(p.get(), &info);
        CHECK(info.channels == 3);
        CHECK(info.pixel_depth == 24);
        CHECK(info.rowbytes == 30);
        Info info2{};
        info2.width = 10;
        info2.color_type = 3;
        info2.bit_depth = 8;
        png_read_transform_info(p.get(), &info2);
        CHECK(info2.channels == 1);
    }
    // init transformations: gamma defaults + palette composite
    {
        auto p = make_png();
        p->color_type = 3;
        p->bit_depth = 8;
        Color pal[2] = {{100, 0, 0}, {0, 100, 0}};
        uint8_t alpha[2] = {0, 255};
        p->palette = pal;
        p->num_palette = 2;
        p->num_trans = 2;
        p->trans_alpha = alpha;
        p->transformations = 0x80;
        p->background.red = 9;
        p->background.green = 8;
        p->background.blue = 7;
        png_init_read_transformations(p.get());
        CHECK(p->colorspace.gamma == 100000 && p->screen_gamma == 100000);
        CHECK(pal[0].red == 9 && pal[0].green == 8 && pal[0].blue == 7);
        CHECK(!(p->transformations & 0x80));
    }
    // do_read_transformations: palette expand
    {
        auto p = make_png();
        Color pal[3] = {{255, 0, 0}, {0, 255, 0}, {0, 0, 255}};
        uint8_t alpha[2] = {128, 255};
        p->palette = pal;
        p->num_palette = 3;
        p->num_trans = 2;
        p->trans_alpha = alpha;
        p->transformations = 0x1000;
        uint8_t buf[32] = {0, 0, 1, 2};
        p->row_buf = buf;
        RowInfo r = make_row(3, 3, 3, 8, 1);
        png_do_read_transformations(p.get(), &r);
        CHECK(r.color_type == 6 && r.rowbytes == 12);
        CHECK(buf[1] == 255 && buf[4] == 128);
        CHECK(buf[5] == 0 && buf[6] == 255 && buf[8] == 255);
        CHECK(buf[11] == 255 && buf[12] == 255); // idx 2 >= num_trans
    }
    // do_read_transformations: rgb_to_gray + filler + bgr order
    {
        auto p = make_png();
        p->mode = 1;
        p->rgb_to_gray_red_coeff = 0x1b38;
        p->rgb_to_gray_green_coeff = 0x5b8a;
        p->transformations = 0x600000;
        uint8_t buf[32] = {0, 255, 255, 255, 0, 0, 0};
        p->row_buf = buf;
        RowInfo r = make_row(2, 6, 2, 8, 3);
        png_do_read_transformations(p.get(), &r);
        CHECK(r.color_type == 0 && r.channels == 1 && r.rowbytes == 2);
        CHECK(buf[1] == 255 && buf[2] == 0);
    }
    // do_read_transformations: background composite RGBA8, no gamma tables
    {
        auto p = make_png();
        p->transformations = 0x80;
        p->background.red = 0;
        p->background.green = 0;
        p->background.blue = 0;
        uint8_t buf[32] = {0, 200, 100, 50, 128};
        p->row_buf = buf;
        RowInfo r = make_row(1, 4, 6, 8, 4);
        png_do_read_transformations(p.get(), &r);
        // div255(200*128) = 100 (approx), alpha unchanged
        CHECK(buf[1] == 100 && buf[4] == 128);
    }
    // do_read_transformations: packing + shift + scale16 + user fn
    {
        auto p = make_png();
        p->transformations = 0x4;
        uint8_t buf[32] = {0, 0x1b};
        p->row_buf = buf;
        RowInfo r = make_row(4, 1, 0, 2, 1);
        png_do_read_transformations(p.get(), &r);
        CHECK(r.bit_depth == 8 && buf[1] == 0 && buf[2] == 1 && buf[4] == 3);

        auto q = make_png();
        q->transformations = 0x4000000;
        uint8_t buf2[32] = {0, 0xff, 0xff, 0x80, 0x00};
        q->row_buf = buf2;
        RowInfo r2 = make_row(2, 4, 0, 16, 1);
        png_do_read_transformations(q.get(), &r2);
        CHECK(r2.bit_depth == 8 && buf2[1] == 255 && buf2[2] == 128);
    }
    {
        auto p = make_png();
        p->transformations = 0x100000;
        p->user_transform_depth = 8;
        p->user_transform_channels = 3;
        p->read_user_transform_fn = [](Png*, RowInfo*, uint8_t* data) {
            data[0] = 77;
        };
        uint8_t buf[32] = {0, 1, 2, 3};
        p->row_buf = buf;
        RowInfo r = make_row(1, 3, 2, 8, 3);
        png_do_read_transformations(p.get(), &r);
        CHECK(buf[1] == 77 && r.rowbytes == 3);
    }
    // do_read_transformations: NULL row / uninitialized
    {
        auto p = make_png();
        RowInfo r = make_row(1, 1, 0, 8, 1);
        bool threw = false;
        try {
            png_do_read_transformations(p.get(), &r);
        } catch (const PngError& e) {
            threw = e.message == "NULL row buffer";
        }
        CHECK(threw);
        uint8_t buf[4] = {0};
        p->row_buf = buf;
        p->flags = 0x4000;
        threw = false;
        try {
            png_do_read_transformations(p.get(), &r);
        } catch (const PngError& e) {
            threw = e.message == "Uninitialized row";
        }
        CHECK(threw);
    }

    if (failures == 0)
        std::printf("test_lib_l19_libpng: all checks passed\n");
    return failures ? 1 : 0;
}
