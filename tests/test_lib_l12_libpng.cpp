// Host tests for the L12_libpng chunk. Reversed != verified: these check
// the decoded behaviour on the host only, not on device.
// png_error throws to model its noreturn contract (as in L15/L16/L20).

#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "../source/library/libpng/L12Png.h"

static int g_checks = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        ++g_checks;                                                     \
        if (!(cond)) {                                                  \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__,          \
                         __LINE__, #cond);                              \
            std::exit(1);                                               \
        }                                                               \
    } while (0)

// --- Stubs for callee from other chunks ------------------------------------
struct PngError {
    std::string message;
};
static std::string g_last_warning;
static std::string g_last_report;
static int g_last_report_level = -1;
static int g_free_count = 0;
static int g_destroy_read_count = 0;
static int g_destroy_write_count = 0;

extern "C" {
[[noreturn]] void png_error(png_struct_def*, const char* msg) {
    throw PngError{msg};
}
void png_warning(png_struct_def*, const char* msg) { g_last_warning = msg; }
void png_benign_error(png_struct_def*, const char* msg) {
    g_last_warning = msg;
}
void png_chunk_report(png_struct_def*, const char* msg, int32 level) {
    g_last_report = msg;
    g_last_report_level = level;
}
void* png_malloc(png_struct_def*, size_t size) { return std::malloc(size); }
void* png_malloc_warn(png_struct_def*, size_t size) {
    return std::malloc(size);
}
void* png_malloc_base(png_struct_def*, size_t size) {
    return std::malloc(size);
}
void* png_calloc(png_struct_def*, size_t size) {
    return std::calloc(1, size);
}
void png_free(png_struct_def*, void* ptr) {
    ++g_free_count;
    std::free(ptr);
}
void png_set_error_fn(png_struct_def* p, void* error_ptr,
                      png_error_fn error_fn, png_error_fn warning_fn) {
    p->error_ptr = error_ptr;
    p->error_fn = error_fn;
    p->warning_fn = warning_fn;
}
void png_set_mem_fn(png_struct_def* p, void* mem_ptr,
                    png_malloc_ptr malloc_fn, png_free_ptr free_fn) {
    p->mem_ptr = mem_ptr;
    p->malloc_fn = malloc_fn;
    p->free_fn = free_fn;
}
size_t png_safecat(char* buffer, size_t buffer_size, size_t pos,
                   const char* string) {
    if (pos >= buffer_size)
        return pos;
    size_t i = 0;
    while (string[i] && pos + i + 1 < buffer_size) {
        buffer[pos + i] = string[i];
        ++i;
    }
    buffer[pos + i] = '\0';
    return pos + i;
}
const char* png_format_number(char* start, char* end, int32 format,
                              int32 number) {
    if (format == 3)
        std::snprintf(start, end - start, "%x", number);
    else if (format == 2)
        std::snprintf(start, end - start, "%02d", number);
    else
        std::snprintf(start, end - start, "%d", number);
    return start;
}
[[noreturn]] void png_fixed_error() {
    std::fprintf(stderr, "png_fixed_error called\n");
    std::exit(2);
}
int32 png_safe_execute(png_image* image, int32 (*function)(png_image*),
                       png_image* arg) {
    (void)image;
    return function(arg);
}
void png_destroy_read_struct(png_struct_def** p, png_info_def** i,
                             png_info_def**) {
    ++g_destroy_read_count;
    *p = nullptr;
    if (i)
        *i = nullptr;
}
void png_destroy_write_struct(png_struct_def** p, png_info_def** i) {
    ++g_destroy_write_count;
    *p = nullptr;
    if (i)
        *i = nullptr;
}
void png_save_uint_32(uint8* buf, uint32 i) {
    buf[0] = uint8(i >> 24);
    buf[1] = uint8(i >> 16);
    buf[2] = uint8(i >> 8);
    buf[3] = uint8(i);
}
// Minimal zlib stand-ins (not the real CRC/adler; only shape matters here).
uint64 crc32(uint64 crc, const uint8* buf, uint32 len) {
    if (buf == nullptr)
        return 0;
    for (uint32 i = 0; i < len; ++i)
        crc = crc * 33 + buf[i];
    return crc & 0xffffffffu;
}
uint64 adler32(uint64 adler, const uint8* buf, uint32 len) {
    if (buf == nullptr)
        return 1;
    for (uint32 i = 0; i < len; ++i)
        adler += buf[i];
    return adler & 0xffffffffu;
}
int32 inflateReset(png_zstream*) { return 0; }
} // extern "C"

static png_struct_def MakePng() {
    png_struct_def p;
    std::memset(&p, 0, sizeof(p));
    p.user_width_max = 1000000;
    p.user_height_max = 1000000;
    p.user_chunk_malloc_max = 8000000;
    return p;
}

int main() {
    // Signature helpers
    {
        png_struct_def p = MakePng();
        png_set_sig_bytes(&p, -8);
        CHECK(p.sig_bytes == 8);
        png_set_sig_bytes(&p, INT32_MIN);
        CHECK(p.sig_bytes == 0); // quirk
        bool threw = false;
        try {
            png_set_sig_bytes(&p, 9);
        } catch (const PngError& e) {
            threw = e.message == "Too many bytes for PNG signature";
        }
        CHECK(threw);
        const uint8 sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
        CHECK(png_sig_cmp(sig, 0, 8) == 0);
        CHECK(png_sig_cmp(sig, 0, 0) == -1);
        CHECK(png_sig_cmp(sig, 8, 1) == -1);
        uint8 bad[8];
        std::memcpy(bad, sig, 8);
        bad[3] ^= 1;
        CHECK(png_sig_cmp(bad, 0, 8) != 0);
    }

    // Version / creation
    CHECK(png_access_version_number() == 10634);
    CHECK(std::strcmp(png_get_libpng_ver(nullptr), "1.6.34") == 0);
    CHECK(png_get_header_version(nullptr)[0] == ' ');
    {
        png_struct_def* p =
            png_create_png_struct("1.6.34", nullptr, nullptr, nullptr,
                                  nullptr, nullptr, nullptr);
        CHECK(p != nullptr);
        CHECK(p->user_width_max == 1000000);
        CHECK(p->zstream.opaque == p);
        CHECK(p->zstream.zalloc == &png_zalloc);
        png_info_def* info = png_create_info_struct(p);
        CHECK(info != nullptr && info->width == 0);
        png_destroy_info_struct(p, &info);
        CHECK(info == nullptr);
        std::free(p);
        CHECK(png_create_png_struct("1.0.12", nullptr, nullptr, nullptr,
                                    nullptr, nullptr, nullptr) == nullptr);
    }

    // CRC gating
    {
        png_struct_def p = MakePng();
        png_reset_crc(&p);
        CHECK(p.crc == 0);
        std::memcpy(p.chunk_name, "IHDR", 4);
        const uint8 data[4] = {1, 2, 3, 4};
        png_calculate_crc(&p, data, 4);
        CHECK(p.crc != 0);
        uint32 crc1 = p.crc;
        p.flags |= 0x800; // critical chunk CRC disabled
        png_calculate_crc(&p, data, 4);
        CHECK(p.crc == crc1);
    }

    // RFC1123 time
    {
        png_struct_def p = MakePng();
        png_time t = {2026, 12, 17, 9, 34, 5};
        const char* s = png_convert_to_rfc1123(&p, &t);
        CHECK(s != nullptr);
        CHECK(std::strcmp(s, "17 Dec 2026 09:34:05 +0000") == 0);
        t.month = 13;
        CHECK(png_convert_to_rfc1123(&p, &t) == nullptr);
    }

    // Grayscale palette + unknown chunk handling
    {
        png_color pal[16];
        png_build_grayscale_palette(2, pal);
        CHECK(pal[0].red == 0 && pal[1].red == 85 && pal[3].red == 255);
        png_struct_def p = MakePng();
        uint8 list[10] = {'t', 'E', 'X', 't', 1, 'g', 'A', 'M', 'A', 2};
        p.chunk_list = list;
        p.num_chunk_list = 2;
        CHECK(png_chunk_unknown_handling(&p, 0x67414d41) == 2); // gAMA
        CHECK(png_chunk_unknown_handling(&p, 0x49444154) == 0); // IDAT
    }

    // zstream error messages
    {
        png_struct_def p = MakePng();
        png_zstream_error(&p, -3);
        CHECK(std::strcmp(p.zstream.msg, "damaged LZ stream") == 0);
        p.zstream.msg = nullptr;
        png_zstream_error(&p, 99);
        CHECK(std::strcmp(p.zstream.msg, "unexpected zlib return code") == 0);
        CHECK(png_reset_zstream(nullptr) == -2);
        CHECK(png_reset_zstream(&p) == 0);
    }

    // Colorspace gamma / sRGB / chromaticities
    {
        png_struct_def p = MakePng();
        png_colorspace cs;
        std::memset(&cs, 0, sizeof(cs));
        png_colorspace_set_gamma(&p, &cs, 45455);
        CHECK(cs.gamma == 45455 && (cs.flags & 9) == 9);
        png_colorspace_set_gamma(&p, &cs, 10); // out of range
        CHECK(cs.flags & 0x8000);

        std::memset(&cs, 0, sizeof(cs));
        CHECK(png_colorspace_set_sRGB(&p, &cs, 0) == 1);
        CHECK(cs.gamma == 45455 && cs.end_points_xy.x_red == 64000);
        CHECK(png_colorspace_set_sRGB(&p, &cs, 0) == 0); // duplicate

        png_xy xy = {64000, 33000, 30000, 60000, 15000, 6000, 31270, 32900};
        png_XYZ xyz;
        CHECK(png_colorspace_check_xy(&xyz, &xy) == 0);
        CHECK(std::abs(xyz.red_Y - 21264) < 200);
        png_xy back;
        CHECK(png_xy_from_XYZ(&back, &xyz) == 0);
        CHECK(png_colorspace_endpoints_match(&xy, &back, 100));

        std::memset(&cs, 0, sizeof(cs));
        CHECK(png_colorspace_set_chromaticities(&p, &cs, &xy, 2) == 2);
        CHECK(cs.flags & 0x42); // endpoints + match-sRGB

        // rgb coefficients from sRGB endpoints
        p.colorspace = cs;
        png_colorspace_set_rgb_coefficients(&p);
        CHECK(p.rgb_to_gray_red_coeff + p.rgb_to_gray_green_coeff <= 0x8000);
        CHECK(p.rgb_to_gray_green_coeff > p.rgb_to_gray_red_coeff);
    }

    // ICC header checks
    {
        png_struct_def p = MakePng();
        png_colorspace cs;
        std::memset(&cs, 0, sizeof(cs));
        CHECK(png_icc_check_length(&p, &cs, "test", 100) == 0);
        CHECK(cs.flags & 0x8000);
        std::memset(&cs, 0, sizeof(cs));
        uint8 profile[256];
        std::memset(profile, 0, sizeof(profile));
        auto be32 = [&](int off, uint32 v) {
            profile[off] = uint8(v >> 24);
            profile[off + 1] = uint8(v >> 16);
            profile[off + 2] = uint8(v >> 8);
            profile[off + 3] = uint8(v);
        };
        be32(0, 256);
        be32(12, 0x6d6e7472); // mntr
        be32(16, 0x52474220); // RGB
        be32(20, 0x58595a20); // XYZ
        be32(36, 0x61637370); // acsp
        std::memcpy(profile + 68,
                    "\x00\x00\xf6\xd6\x00\x01\x00\x00\x00\x00\xd3\x2d", 12);
        be32(128, 0);
        CHECK(png_colorspace_set_ICC(&p, &cs, "test", 256, profile, 2) == 1);
        CHECK(png_icc_check_tag_table(&p, &cs, "test", 256, profile) == 1);
    }

    // Fixed point helpers
    {
        int32 res = 7;
        CHECK(png_muldiv(&res, 3, 100000, 2) == 1 && res == 150000);
        CHECK(png_muldiv(&res, 1, 1, 0) == 0 && res == 150000);
        CHECK(png_fixed(0.45455) == 45455);
        CHECK(png_reciprocal(45455) == 219998);
        CHECK(png_gamma_significant(45455) == 1);
        CHECK(png_gamma_significant(100000) == 0);
        CHECK(png_reciprocal2(45455, 220000) > 90000);
        png_struct_def p = MakePng();
        CHECK(png_muldiv_warn(&p, 1, 1, 0) == 0);
        CHECK(g_last_warning == "fixed point overflow ignored");
    }

    // IHDR validation
    {
        png_struct_def p = MakePng();
        bool threw = false;
        try {
            png_check_IHDR(&p, 64, 64, 8, 2, 0, 0, 0);
        } catch (const PngError&) {
            threw = true;
        }
        CHECK(!threw);
        try {
            png_check_IHDR(&p, 0, 64, 8, 2, 0, 0, 0);
        } catch (const PngError& e) {
            threw = e.message == "Invalid IHDR data";
        }
        CHECK(threw);
        threw = false;
        try {
            png_check_IHDR(&p, 64, 64, 3, 2, 0, 0, 0);
        } catch (const PngError& e) {
            threw = e.message == "Invalid IHDR data";
        }
        CHECK(threw);
    }

    // fp number/string
    CHECK(png_check_fp_string("1.5e10", 6) != 0);
    CHECK(png_check_fp_string("-0.25", 5) != 0);
    CHECK(png_check_fp_string("abc", 3) == 0);
    CHECK(png_check_fp_string("1.2.3", 5) == 0);

    // ascii conversions
    {
        png_struct_def p = MakePng();
        char buf[64];
        png_ascii_from_fixed(&p, buf, sizeof(buf), 45455);
        CHECK(std::strcmp(buf, ".45455") == 0); // no leading zero (quirk)
        png_ascii_from_fixed(&p, buf, sizeof(buf), 100000);
        CHECK(std::strcmp(buf, "1") == 0);
        png_ascii_from_fixed(&p, buf, sizeof(buf), -110000);
        CHECK(std::strcmp(buf, "-1.1") == 0);
        png_ascii_from_fp(&p, buf, sizeof(buf), 1.5, 0);
        CHECK(std::strcmp(buf, "1.5") == 0);
        png_ascii_from_fp(&p, buf, sizeof(buf), 100.0, 0);
        CHECK(std::strcmp(buf, "100") == 0); // fixed form, e-ndigits<=2
        png_ascii_from_fp(&p, buf, sizeof(buf), 0.01, 0);
        CHECK(std::strcmp(buf, "0.01") == 0);
        png_ascii_from_fp(&p, buf, sizeof(buf), 0.0, 0);
        CHECK(std::strcmp(buf, "0") == 0);
        png_ascii_from_fp(&p, buf, sizeof(buf),
                          std::numeric_limits<double>::quiet_NaN(), 0);
        CHECK(std::strcmp(buf, "-inf") == 0); // quirk
    }

    // Gamma correction + tables
    {
        CHECK(png_gamma_8bit_correct(0, 45455) == 0);
        CHECK(png_gamma_8bit_correct(255, 45455) == 255);
        CHECK(png_gamma_8bit_correct(128, 45455) > 128);
        CHECK(png_gamma_16bit_correct(65535, 45455) == 65535);
        png_struct_def p = MakePng();
        p.bit_depth = 8;
        CHECK(png_gamma_correct(&p, 128, 45455) ==
              png_gamma_8bit_correct(128, 45455));

        p.colorspace.gamma = 45455;
        p.screen_gamma = 220000;
        png_build_gamma_table(&p, 8);
        CHECK(p.gamma_table != nullptr);
        CHECK(p.gamma_table[0] == 0 && p.gamma_table[255] == 255);
        png_destroy_gamma_table(&p);
        CHECK(p.gamma_table == nullptr);

        p.color_type = 2;
        p.sig_bit.red = p.sig_bit.green = p.sig_bit.blue = 8;
        png_build_gamma_table(&p, 16);
        CHECK(p.gamma_16_table != nullptr);
        CHECK(p.gamma_shift == 8);
        png_destroy_gamma_table(&p);
        CHECK(p.gamma_16_table == nullptr);
    }

    // free_data / data_freer
    {
        png_struct_def p = MakePng();
        png_info_def info;
        std::memset(&info, 0, sizeof(info));
        info.palette = static_cast<png_color*>(std::malloc(3));
        info.num_palette = 1;
        info.valid = 0x8;
        png_data_freer(&p, &info, 1, 0x1000);
        CHECK(info.free_me & 0x1000);
        int before = g_free_count;
        png_free_data(&p, &info, 0xffff, -1);
        CHECK(info.palette == nullptr && info.num_palette == 0);
        CHECK(g_free_count > before);
        bool threw = false;
        try {
            png_data_freer(&p, &info, 7, 0);
        } catch (const PngError& e) {
            threw = e.message == "Unknown freer parameter in png_data_freer";
        }
        CHECK(threw);
    }

    // set_option (low-byte truncation quirk)
    {
        png_struct_def p = MakePng();
        p.options = 0x1234;
        CHECK(png_set_option(&p, 0, 1) == 0);
        CHECK(p.options == 0x37); // (0x34 & ~3) | 3, truncated to byte
        CHECK(png_set_option(&p, 1, 1) == 1); // odd option invalid
        CHECK(png_set_option(nullptr, 0, 1) == 1);
    }

    // png_image free/error
    {
        png_image image;
        std::memset(&image, 0, sizeof(image));
        // Orig png_image_free_function png_free()s the
        // png_control itself (disasm 0x290028), so it must be
        // heap-allocated like png_image_read_init does; a
        // stack control aborts in free().
        png_control* control = static_cast<png_control*>(
            std::calloc(1, sizeof(png_control)));
        png_struct_def p = MakePng();
        control->png_ptr = &p;
        image.opaque = control;
        int before = g_destroy_read_count;
        CHECK(png_image_error(&image, "boom") == 0);
        CHECK(std::strcmp(image.message, "boom") == 0);
        CHECK(image.warning_or_error & 2);
        CHECK(image.opaque == nullptr);
        CHECK(g_destroy_read_count == before + 1);
    }

    // io ptr + save_int_32
    {
        png_struct_def p = MakePng();
        int marker = 0;
        png_init_io(&p, &marker);
        CHECK(png_get_io_ptr(&p) == &marker);
        CHECK(png_get_io_ptr(nullptr) == nullptr);
        uint8 buf[4];
        png_save_int_32(buf, -1);
        CHECK(buf[0] == 0xff && buf[3] == 0xff);
    }

    std::printf("test_lib_l12_libpng: %d checks passed\n", g_checks);
    return 0;
}
