// Host tests for L13_libpng pngget.c getters (65 functions).
// Externals (png_muldiv/png_muldiv_warn/png_fixed/png_warning/
// png_check_IHDR) are stubbed here only. Reversed != verified:
// these pin the disassembly behaviour, not device behaviour.
#undef NDEBUG
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "library/libpng/L13PngGet.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
bool Near(double a, double b) { return std::fabs(a - b) < 1e-6; }

// Stub state.
int g_muldiv_calls = 0;
int g_muldiv_fail = 0;
int g_warn_calls = 0;
int g_check_ihdr_calls = 0;
char g_warning[128] = {};
} // namespace

extern "C" {
int32 png_muldiv(int32* res, int32 a, int32 b, int32 divisor) {
    ++g_muldiv_calls;
    if (g_muldiv_fail)
        return 0;
    *res = static_cast<int32>(static_cast<int64>(a) * b / divisor);
    return 1;
}
int32 png_muldiv_warn(png_struct_def*, int32 a, int32 b, int32 divisor) {
    return static_cast<int32>(static_cast<int64>(a) * b / divisor);
}
int32 png_fixed(png_struct_def*, double fp, const char*) {
    return static_cast<int32>(fp * 100000.0 + (fp >= 0 ? 0.5 : -0.5));
}
void png_warning(png_struct_def*, const char* message) {
    ++g_warn_calls;
    std::strncpy(g_warning, message, sizeof(g_warning) - 1);
}
void png_check_IHDR(png_struct_def*, uint32, uint32, int32, int32, int32,
                    int32, int32) {
    ++g_check_ihdr_calls;
}
} // extern "C"

int main() {
    png_struct_def png{};
    png_info_def info{};
    info.width = 640;
    info.height = 480;
    info.valid = 0x1FFFF;
    info.rowbytes = 2560;
    info.bit_depth = 8;
    info.color_type = 3;
    info.compression_type = 0;
    info.filter_type = 1;
    info.interlace_type = 1;
    info.channels = 1;
    info.num_palette = 17;
    info.num_trans = 5;
    std::memcpy(info.signature, "\x89PNG\r\n\x1a\n", 8);
    info.gamma_fixed = 45455;
    info.x_white = 31270; info.y_white = 32900;
    info.x_red = 64000; info.y_red = 33000;
    info.x_green = 30000; info.y_green = 60000;
    info.x_blue = 15000; info.y_blue = 6000;
    info.red_X = 41240; info.blue_Z = 95050;
    info.rendering_intent = 2;
    info.color_valid = 0x3;
    info.x_offset = 25400; info.y_offset = -12700;
    info.offset_unit_type = 1;
    info.x_pixels_per_unit = 10000; info.y_pixels_per_unit = 5000;
    info.phys_unit_type = 1;
    info.num_exif = 42;
    uint8 exif_bytes[4] = {1, 2, 3, 4};
    info.exif = exif_bytes;
    uint16 hist[2] = {7, 9};
    info.hist = hist;
    info.num_text = 3;
    info.pcal_X0 = -1; info.pcal_X1 = 255;
    info.pcal_type = 1; info.pcal_nparams = 2;
    info.unknown_chunks_num = 4;
    info.splt_palettes_num = 6;
    info.scal_unit = 1;
    char scal_w[] = "2.5";
    char scal_h[] = "0.5";
    info.scal_width = scal_w;
    info.scal_height = scal_h;
    uint8* rows[2] = {nullptr, nullptr};
    info.row_pointers = rows;
    uint8 trans[3] = {0, 128, 255};
    info.trans_alpha = trans;
    char iccp_name[] = "prof";
    uint8 profile[8] = {0, 0, 1, 0, 9, 9, 9, 9}; // be32 len 256
    info.iccp_name = iccp_name;
    info.iccp_profile = profile;

    png.palette_max = 123;
    png.rgb_to_gray_status = 1;
    int user_chunk = 0;
    png.user_chunk_ptr = &user_chunk;
    png.buffer_size_1F0 = 8192;
    png.buffer_size_4A0 = 4096;
    png.user_width_max = 100000;
    png.user_height_max = 90000;
    png.chunk_cache_max = 50;
    png.chunk_malloc_max = 8000000;
    png.io_state = 3;
    png.io_chunk_type = 0x49484452;

    // Basic getters + null behaviour.
    CHECK(png_get_valid(&png, &info, 0x80) == 0x80);
    CHECK(png_get_valid(nullptr, &info, 0x80) == 0);
    CHECK(png_get_rowbytes(&png, &info) == 2560);
    CHECK(png_get_rows(&png, &info) == rows);
    CHECK(png_get_image_width(&png, &info) == 640);
    CHECK(png_get_image_height(&png, &info) == 480);
    CHECK(png_get_bit_depth(&png, &info) == 8);
    CHECK(png_get_color_type(&png, &info) == 3);
    CHECK(png_get_filter_type(&png, &info) == 1);
    CHECK(png_get_interlace_type(&png, &info) == 1);
    CHECK(png_get_compression_type(&png, &info) == 0);
    CHECK(png_get_channels(&png, &info) == 1);
    CHECK(png_get_signature(&png, &info) == info.signature);
    CHECK(png_get_signature(&png, nullptr) == nullptr);
    CHECK(png_get_image_width(nullptr, nullptr) == 0);

    // pHYs family.
    CHECK(png_get_x_pixels_per_meter(&png, &info) == 10000);
    CHECK(png_get_y_pixels_per_meter(&png, &info) == 5000);
    CHECK(png_get_pixels_per_meter(&png, &info) == 0); // x != y
    CHECK(Near(png_get_pixel_aspect_ratio(&png, &info), 0.5));
    CHECK(png_get_pixel_aspect_ratio_fixed(&png, &info) == 50000);
    CHECK(png_get_pixels_per_inch(&png, &info) == 0); // x != y -> muldiv(0)
    CHECK(png_get_x_pixels_per_inch(&png, &info) == 254);
    CHECK(png_get_y_pixels_per_inch(&png, &info) == 127);
    uint32 rx = 0, ry = 0;
    int32 unit = -1;
    CHECK(png_get_pHYs(&png, &info, &rx, &ry, &unit) == 0x80);
    CHECK(rx == 10000 && ry == 5000 && unit == 1);
    CHECK(png_get_pHYs(&png, &info, nullptr, nullptr, nullptr) == 0);
    CHECK(png_get_pHYs_dpi(&png, &info, &rx, &ry, &unit) == 0x80);
    CHECK(rx == 254 && ry == 127 && unit == 1);
    // dpi conversion skipped when unit_type is null (quirk).
    CHECK(png_get_pHYs_dpi(&png, &info, &rx, nullptr, nullptr) == 0x80);
    CHECK(rx == 10000);
    info.y_pixels_per_unit = 10000;
    CHECK(png_get_pixels_per_meter(&png, &info) == 10000);
    CHECK(png_get_pixels_per_inch(&png, &info) == 254);
    info.x_pixels_per_unit = 0x80000000u;
    info.y_pixels_per_unit = 0x80000000u;
    const int calls_before = g_muldiv_calls;
    CHECK(png_get_x_pixels_per_inch(&png, &info) == 0);
    CHECK(g_muldiv_calls == calls_before); // sign bit: no muldiv
    CHECK(png_get_pixel_aspect_ratio_fixed(&png, &info) == 0);
    info.x_pixels_per_unit = 10000;
    info.y_pixels_per_unit = 5000;
    g_muldiv_fail = 1;
    CHECK(png_get_x_pixels_per_inch(&png, &info) == 0);
    g_muldiv_fail = 0;

    // oFFs family.
    CHECK(png_get_x_offset_microns(&png, &info) == 25400);
    CHECK(png_get_y_offset_microns(&png, &info) == -12700);
    CHECK(png_get_x_offset_pixels(&png, &info) == 0); // unit is microns
    CHECK(png_get_y_offset_pixels(&png, &info) == 0);
    CHECK(png_get_x_offset_inches_fixed(&png, &info) == 100000);
    CHECK(png_get_y_offset_inches_fixed(&png, &info) == -50000);
    CHECK(png_get_x_offset_inches_fixed(nullptr, nullptr) == 0);
    CHECK(Near(png_get_x_offset_inches(&png, &info), 25400 * 3.937e-5));
    CHECK(Near(png_get_y_offset_inches(&png, &info), -12700 * 3.937e-5));
    int32 ox = 0, oy = 0;
    CHECK(png_get_oFFs(&png, &info, &ox, &oy, &unit) == 0x100);
    CHECK(ox == 25400 && oy == -12700 && unit == 1);
    info.offset_unit_type = 0;
    CHECK(png_get_x_offset_pixels(&png, &info) == 25400);
    CHECK(png_get_y_offset_pixels(&png, &info) == -12700);
    CHECK(png_get_x_offset_microns(&png, &info) == 0);
    info.offset_unit_type = 1;

    // Colour chunks.
    png_color_16* bkgd = nullptr;
    CHECK(png_get_bKGD(&png, &info, &bkgd) == 0x20);
    CHECK(bkgd == &info.background);
    double wx, wy, rxr, ryr, gx, gy, bx, by;
    CHECK(png_get_cHRM(&png, &info, &wx, &wy, &rxr, &ryr, &gx, &gy, &bx,
                       &by) == 0x4); // cHRM family returns 4
    CHECK(Near(wx, 0.3127) && Near(by, 0.06));
    double xyz[9] = {};
    CHECK(png_get_cHRM_XYZ(&png, &info, &xyz[0], &xyz[1], &xyz[2], &xyz[3],
                           &xyz[4], &xyz[5], &xyz[6], &xyz[7],
                           &xyz[8]) == 0x4); // cHRM family returns 4
    CHECK(Near(xyz[0], 0.4124) && Near(xyz[8], 0.9505));
    int32 ixyz[9] = {};
    CHECK(png_get_cHRM_XYZ_fixed(&png, &info, &ixyz[0], &ixyz[1], &ixyz[2],
                                 &ixyz[3], &ixyz[4], &ixyz[5], &ixyz[6],
                                 &ixyz[7], &ixyz[8]) == 0x4); // cHRM family returns 4
    CHECK(ixyz[0] == 41240 && ixyz[8] == 95050);
    int32 ichrm[8] = {};
    CHECK(png_get_cHRM_fixed(&png, &info, &ichrm[0], &ichrm[1], &ichrm[2],
                             &ichrm[3], &ichrm[4], &ichrm[5], &ichrm[6],
                             &ichrm[7]) == 0x4); // cHRM family returns 4
    CHECK(ichrm[0] == 31270 && ichrm[7] == 6000);
    int32 gamma_fixed = 0;
    double gamma = 0;
    CHECK(png_get_gAMA_fixed(&png, &info, &gamma_fixed) == 0x1);
    CHECK(gamma_fixed == 45455);
    CHECK(png_get_gAMA(&png, &info, &gamma) == 0x1);
    CHECK(Near(gamma, 0.45455));
    info.color_valid = 0; // gAMA/cHRM gate is color_valid, not valid
    CHECK(png_get_gAMA(&png, &info, &gamma) == 0);
    CHECK(png_get_cHRM_fixed(&png, &info, &ichrm[0], nullptr, nullptr,
                             nullptr, nullptr, nullptr, nullptr,
                             nullptr) == 0);
    info.color_valid = 0x3;
    int32 intent = -1;
    CHECK(png_get_sRGB(&png, &info, &intent) == 0x800);
    CHECK(intent == 2);
    char* iccp_out = nullptr;
    int32 iccp_comp = -1;
    uint8* iccp_prof = nullptr;
    uint32 iccp_len = 0;
    CHECK(png_get_iCCP(&png, &info, &iccp_out, &iccp_comp, &iccp_prof,
                       &iccp_len) == 0x1000);
    CHECK(iccp_out == iccp_name && iccp_prof == profile);
    CHECK(iccp_len == 256 && iccp_comp == 0);

    // Remaining chunk getters.
    png_sPLT_t* splt = reinterpret_cast<png_sPLT_t*>(0x1);
    CHECK(png_get_sPLT(&png, &info, &splt) == 6);
    CHECK(splt == nullptr);
    uint8* exif_out = nullptr;
    CHECK(png_get_eXIf(&png, &info, &exif_out) == 0);
    CHECK(g_warn_calls == 1);
    CHECK(std::strstr(g_warning, "png_get_eXIf_1") != nullptr);
    uint32 num_exif = 0;
    CHECK(png_get_eXIf_1(&png, &info, &num_exif, &exif_out) == 0x10000);
    CHECK(num_exif == 42 && exif_out == exif_bytes);
    uint16* hist_out = nullptr;
    CHECK(png_get_hIST(&png, &info, &hist_out) == 0x40);
    CHECK(hist_out == hist);
    uint32 w = 0, h = 0;
    int32 bd = 0, ct = 0, it = 0, comp = 0, filt = 0;
    CHECK(png_get_IHDR(&png, &info, &w, &h, &bd, &ct, &it, &comp, &filt) ==
          1);
    CHECK(w == 640 && h == 480 && bd == 8 && ct == 3 && it == 1 &&
          comp == 0 && filt == 1);
    CHECK(g_check_ihdr_calls == 1);
    CHECK(png_get_IHDR(nullptr, &info, &w, &h, &bd, &ct, &it, &comp,
                       &filt) == 0);
    char* purpose = reinterpret_cast<char*>(0x1);
    char* units = reinterpret_cast<char*>(0x1);
    char** params = reinterpret_cast<char**>(0x1);
    int32 x0 = 0, x1 = 0, ptype = 0, nparams = 0;
    CHECK(png_get_pCAL(&png, &info, &purpose, &x0, &x1, &ptype, &nparams,
                       &units, &params) == 0x400);
    CHECK(purpose == nullptr && x0 == -1 && x1 == 255 && ptype == 1 &&
          nparams == 2 && units == nullptr && params == nullptr);
    int32 scal_unit = 0, scal_wf = 0, scal_hf = 0;
    CHECK(png_get_sCAL_fixed(&png, &info, &scal_unit, &scal_wf, &scal_hf) ==
          0x4000);
    CHECK(scal_unit == 1 && scal_wf == 250000 && scal_hf == 50000);
    double scal_wd = 0, scal_hd = 0;
    CHECK(png_get_sCAL(&png, &info, &scal_unit, &scal_wd, &scal_hd) ==
          0x4000);
    CHECK(Near(scal_wd, 2.5) && Near(scal_hd, 0.5));
    char* scal_ws = nullptr;
    char* scal_hs = nullptr;
    CHECK(png_get_sCAL_s(&png, &info, &scal_unit, &scal_ws, &scal_hs) ==
          0x4000);
    CHECK(scal_ws == scal_w && scal_hs == scal_h);
    png_color* palette = reinterpret_cast<png_color*>(0x1);
    int32 num_palette = 0;
    CHECK(png_get_PLTE(&png, &info, &palette, &num_palette) == 0x8);
    CHECK(palette == nullptr && num_palette == 17);
    png_color_8* sbit = nullptr;
    CHECK(png_get_sBIT(&png, &info, &sbit) == 0x2);
    CHECK(sbit == &info.sig_bit);
    png_text* text_out = reinterpret_cast<png_text*>(0x1);
    int32 num_text = 0;
    CHECK(png_get_text(&png, &info, &text_out, &num_text) == 3);
    CHECK(text_out == nullptr && num_text == 3);
    info.num_text = 0;
    num_text = 99;
    CHECK(png_get_text(&png, &info, &text_out, &num_text) == 0);
    CHECK(num_text == 0);
    info.num_text = 3;
    png_time* mod_time = nullptr;
    CHECK(png_get_tIME(&png, &info, &mod_time) == 0x200);
    CHECK(mod_time == &info.mod_time);
    uint8* trans_out = nullptr;
    int32 num_trans = 0;
    png_color_16* trans_color = nullptr;
    CHECK(png_get_tRNS(&png, &info, &trans_out, &num_trans, &trans_color) ==
          0x10);
    CHECK(trans_out == trans && num_trans == 5);
    CHECK(trans_color == &info.trans_color);
    // Palette quirk: trans_color stored but return 0.
    trans_color = nullptr;
    CHECK(png_get_tRNS(&png, &info, nullptr, nullptr, &trans_color) == 0);
    CHECK(trans_color == &info.trans_color);
    // Non-palette: trans_alpha forced to null.
    info.color_type = 2;
    trans_out = trans;
    CHECK(png_get_tRNS(&png, &info, &trans_out, &num_trans, &trans_color) ==
          0x10);
    CHECK(trans_out == nullptr);
    info.color_type = 3;
    png_unknown_chunk* unknowns = reinterpret_cast<png_unknown_chunk*>(0x1);
    CHECK(png_get_unknown_chunks(&png, &info, &unknowns) == 4);
    CHECK(unknowns == nullptr);

    // png_struct-only getters.
    CHECK(png_get_rgb_to_gray_status(&png) == 1);
    CHECK(png_get_rgb_to_gray_status(nullptr) == 0);
    CHECK(png_get_user_chunk_ptr(&png) == &user_chunk);
    CHECK(png_get_user_chunk_ptr(nullptr) == nullptr);
    CHECK(png_get_compression_buffer_size(&png) == 8192);
    png.mode_byte_165 = 0x80;
    CHECK(png_get_compression_buffer_size(&png) == 4096);
    CHECK(png_get_compression_buffer_size(nullptr) == 0);
    CHECK(png_get_user_width_max(&png) == 100000);
    CHECK(png_get_user_height_max(&png) == 90000);
    CHECK(png_get_chunk_cache_max(&png) == 50);
    CHECK(png_get_chunk_malloc_max(&png) == 8000000);
    CHECK(png_get_user_width_max(nullptr) == 0);
    CHECK(png_get_io_state(&png) == 3);
    CHECK(png_get_io_chunk_type(&png) == 0x49484452);
    CHECK(png_get_palette_max(&png, &info) == 123);
    CHECK(png_get_palette_max(&png, nullptr) == -1);
    CHECK(png_get_palette_max(nullptr, &info) == -1);

    // Invalid-chunk gates.
    info.valid = 0;
    CHECK(png_get_bKGD(&png, &info, &bkgd) == 0);
    CHECK(png_get_PLTE(&png, &info, &palette, &num_palette) == 0);
    CHECK(png_get_x_pixels_per_meter(&png, &info) == 0);
    CHECK(png_get_sCAL_s(&png, &info, &scal_unit, &scal_ws, &scal_hs) == 0);

    if (g_failures == 0)
        std::printf("test_lib_l13_libpng: all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}
