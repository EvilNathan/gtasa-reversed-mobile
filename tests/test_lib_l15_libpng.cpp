// Host tests for L15_libpng (pngset.c setters, 41 functions).
// Externals from other chunks are stubbed here only, with
// recording. png_error throws to model its noreturn contract.
// Reversed != verified: these pin the disassembly behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "library/libpng/L15PngSet.h"

using namespace L15Png;

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

// --- stub state -------------------------------------------------
std::vector<std::string> g_warnings;
std::vector<std::string> g_app_errors;
std::vector<std::string> g_chunk_reports;
std::vector<std::string> g_fixed_names;
int g_sync_calls = 0;
int g_colorspace_ret = 1;
int32 g_last_gamma = 0;
int32 g_last_intent = 0;
png_fixed_point g_last_xy[9] = {};
int g_last_xy_count = 0;
bool g_fail_malloc_warn = false;
bool g_fail_malloc_base = false;
bool g_fail_realloc = false;
uint32 g_free_data_mask = 0;
int g_free_buffer_list_calls = 0;
std::string g_formatted;
int32 g_bad_char = 0;

struct PngError {
    std::string message;
};

png_struct_def* NewPng() {
    return static_cast<png_struct_def*>(
        std::calloc(1, sizeof(png_struct_def)));
}
png_info_def* NewInfo() {
    return static_cast<png_info_def*>(std::calloc(1, sizeof(png_info_def)));
}
} // namespace

extern "C" {

int32 png_colorspace_set_chromaticities(png_struct_def*, png_colorspace*,
                                        const png_fixed_point* xy, int32) {
    g_last_xy_count = 8;
    std::memcpy(g_last_xy, xy, 8 * sizeof(*xy));
    return g_colorspace_ret;
}
int32 png_colorspace_set_endpoints(png_struct_def*, png_colorspace*,
                                   const png_fixed_point* xyz, int32) {
    g_last_xy_count = 9;
    std::memcpy(g_last_xy, xyz, 9 * sizeof(*xyz));
    return g_colorspace_ret;
}
void png_colorspace_set_gamma(png_struct_def*, png_colorspace*,
                              png_fixed_point gamma) {
    g_last_gamma = gamma;
}
int32 png_colorspace_set_sRGB(png_struct_def*, png_colorspace*, int32 intent) {
    g_last_intent = intent;
    return g_colorspace_ret;
}
int32 png_colorspace_set_ICC(png_struct_def*, png_colorspace*, const char*,
                             png_uint_32, const png_byte*, int32) {
    return g_colorspace_ret;
}
void png_colorspace_sync_info(png_struct_def*, png_info_def*) {
    ++g_sync_calls;
}
png_fixed_point png_fixed(png_struct_def*, const char* name, double value) {
    g_fixed_names.emplace_back(name);
    return static_cast<png_fixed_point>(value * 100000.0 + 0.5);
}
void png_check_IHDR(png_struct_def*, png_uint_32, png_uint_32, int32, int32,
                    int32, int32, int32) {}
void png_free(png_struct_def*, void* ptr) { std::free(ptr); }
void* png_malloc_warn(png_struct_def*, std::size_t size) {
    if (g_fail_malloc_warn)
        return nullptr;
    return std::malloc(size != 0 ? size : 1);
}
void* png_malloc(png_struct_def*, std::size_t size) {
    return std::malloc(size != 0 ? size : 1);
}
void* png_calloc(png_struct_def*, std::size_t size) {
    return std::calloc(1, size);
}
void* png_malloc_base(png_struct_def*, std::size_t size) {
    if (g_fail_malloc_base)
        return nullptr;
    return std::malloc(size != 0 ? size : 1);
}
void* png_malloc_array(png_struct_def*, int32 num, int32 size) {
    if (g_fail_malloc_base)
        return nullptr;
    return std::malloc(static_cast<std::size_t>(num) * size);
}
void* png_realloc_array(png_struct_def*, void* old, int32 old_num, int32 add,
                        int32 size) {
    if (g_fail_realloc)
        return nullptr;
    void* fresh =
        std::malloc(static_cast<std::size_t>(old_num + add) * size);
    if (old != nullptr && old_num > 0)
        std::memcpy(fresh, old, static_cast<std::size_t>(old_num) * size);
    return fresh;
}
void png_free_data(png_struct_def*, png_info_def*, png_uint_32 mask, int32) {
    g_free_data_mask |= mask;
}
void png_free_buffer_list(png_struct_def*, void** list) {
    ++g_free_buffer_list_calls;
    *list = nullptr;
}
void png_warning(png_struct_def*, const char* message) {
    g_warnings.emplace_back(message);
}
[[noreturn]] void png_error(png_struct_def*, const char* message) {
    throw PngError{message};
}
void png_app_error(png_struct_def*, const char* message) {
    g_app_errors.emplace_back(message);
}
void png_app_warning(png_struct_def*, const char* message) {
    g_warnings.emplace_back(message);
}
void png_benign_error(png_struct_def*, const char* message) {
    g_warnings.emplace_back(message);
}
void png_chunk_report(png_struct_def*, const char* message, int32) {
    g_chunk_reports.emplace_back(message);
}
int32 png_check_fp_string(const char* str, std::size_t len) {
    if (len == 0)
        return 0;
    for (std::size_t i = 0; i < len; ++i) {
        const char c = str[i];
        if (!(c >= '0' && c <= '9') && c != '.' && c != 'e' && c != 'E' &&
            c != '+' && c != '-')
            return 0;
    }
    return 1;
}
void png_ascii_from_fp(png_struct_def*, char* buffer, std::size_t size,
                       int32 precision, double value) {
    std::snprintf(buffer, size, "%.*g", precision, value);
}
void png_ascii_from_fixed(png_struct_def*, char* buffer, std::size_t size,
                          png_fixed_point value) {
    std::snprintf(buffer, size, "%d.%05d", value / 100000,
                  value % 100000);
}
void png_warning_parameter(char*, int32, const char*) {}
void png_warning_parameter_signed(char*, int32, int32, int32 value) {
    g_bad_char = value;
}
void png_formatted_warning(png_struct_def*, char*, const char* format) {
    g_formatted = format;
}

} // extern "C"

int main() {
    // bKGD / sBIT / oFFs / pHYs / invalid
    {
        auto* png = NewPng();
        auto* info = NewInfo();
        png_color_16 bg{1, 2, 3, 4, 5};
        png_set_bKGD(png, info, &bg);
        CHECK(info->background.gray == 5 && (info->valid & 0x20));
        png_color_8 sb{8, 8, 8, 8, 8};
        png_set_sBIT(png, info, &sb);
        CHECK(info->sig_bit.alpha == 8 && (info->valid & 0x2));
        png_set_oFFs(png, info, -3, 4, 1);
        CHECK(info->x_offset == -3 && info->offset_unit_type == 1 &&
              (info->valid & 0x100));
        png_set_pHYs(png, info, 2835, 2835, 1);
        CHECK(info->x_pixels_per_unit == 2835 && (info->valid & 0x80));
        png_set_invalid(png, info, 0x20);
        CHECK(!(info->valid & 0x20));
        png_set_bKGD(nullptr, info, &bg); // no crash
    }
    // cHRM fixed order + flags + sync; double converts first
    {
        auto* png = NewPng();
        auto* info = NewInfo();
        g_colorspace_ret = 1;
        png_set_cHRM_fixed(png, info, 31270, 32900, 64000, 33000, 30000,
                           60000, 15000, 6000);
        CHECK(g_last_xy[0] == 64000 && g_last_xy[6] == 31270);
        CHECK(info->colorspace.flags & 0x10);
        CHECK(g_sync_calls > 0);
        g_fixed_names.clear();
        png_set_cHRM(nullptr, nullptr, 0.3127, 0.329, 0.64, 0.33, 0.3, 0.6,
                     0.15, 0.06);
        CHECK(g_fixed_names.size() == 8 &&
              g_fixed_names[0] == "cHRM Red X");
        png_set_cHRM_XYZ_fixed(png, info, 1, 2, 3, 4, 5, 6, 7, 8, 9);
        CHECK(g_last_xy_count == 9 && g_last_xy[8] == 9);
        g_fixed_names.clear();
        png_set_cHRM_XYZ(png, info, 1, 2, 3, 4, 5, 6, 7, 8, 9);
        CHECK(g_fixed_names.size() == 9 &&
              g_fixed_names[2] == "cHRM Red Z");
        png_set_gAMA_fixed(png, info, 45455);
        CHECK(g_last_gamma == 45455);
        png_set_gAMA(png, info, 0.45455);
        CHECK(g_last_gamma == 45455);
        png_set_sRGB(png, info, 0);
        png_set_sRGB_gAMA_and_cHRM(png, info, 1);
        CHECK(g_last_intent == 1 && (info->colorspace.flags & 0x18));
    }
    // eXIf dead + eXIf_1 copy/failure quirk
    {
        auto* png = NewPng();
        auto* info = NewInfo();
        g_warnings.clear();
        png_set_eXIf(png, info, 0, nullptr);
        CHECK(g_warnings.size() == 1);
        png_byte data[4] = {1, 2, 3, 4};
        png_set_eXIf_1(png, info, 4, data);
        CHECK(info->num_exif == 4 && info->exif[3] == 4 &&
              (info->valid & 0x10000) && (info->free_me & 0x8000));
        g_fail_malloc_warn = true;
        png_set_eXIf_1(png, info, 7, data);
        g_fail_malloc_warn = false;
        CHECK(info->num_exif == 7 && info->exif == nullptr);
    }
    // IHDR channels/rowbytes
    {
        auto* png = NewPng();
        auto* info = NewInfo();
        png_set_IHDR(png, info, 10, 5, 8, 6, 0, 0, 0);
        CHECK(info->channels == 4 && info->pixel_depth == 32 &&
              info->rowbytes == 40);
        png_set_IHDR(png, info, 10, 5, 1, 0, 0, 0, 0);
        CHECK(info->channels == 1 && info->rowbytes == 2);
        png_set_IHDR(png, info, 10, 5, 8, 3, 1, 0, 0);
        CHECK(info->channels == 1 && info->interlace_type == 1);
    }
    // PLTE + hIST
    {
        auto* png = NewPng();
        auto* info = NewInfo();
        info->color_type = 3;
        info->bit_depth = 2;
        png_color pal[4] = {{1, 2, 3}, {4, 5, 6}, {7, 8, 9}, {10, 11, 12}};
        png_set_PLTE(png, info, pal, 4);
        CHECK(info->num_palette == 4 && png->num_palette == 4 &&
              info->palette[3].blue == 12 && (info->valid & 0x8));
        bool threw = false;
        try {
            png_set_PLTE(png, info, pal, 5);
        } catch (const PngError&) {
            threw = true;
        }
        CHECK(threw); // palette color type: error, not warning
        png_uint_16 hist[4] = {9, 8, 7, 6};
        png_set_hIST(png, info, hist);
        CHECK(info->hist[2] == 7 && (info->valid & 0x40));
        info->num_palette = 0;
        g_warnings.clear();
        png_set_hIST(png, info, hist);
        CHECK(g_warnings.size() == 1);
    }
    // pCAL / sCAL
    {
        auto* png = NewPng();
        auto* info = NewInfo();
        char p0[] = "1.0";
        char p1[] = "2.5e3";
        char* params[2] = {p0, p1};
        png_set_pCAL(png, info, "purpose", 0, 255, 0, 2, "units", params);
        CHECK(std::strcmp(info->pcal_purpose, "purpose") == 0 &&
              std::strcmp(info->pcal_params[1], "2.5e3") == 0 &&
              info->pcal_params[2] == nullptr && (info->valid & 0x400));
        g_chunk_reports.clear();
        png_set_pCAL(png, info, "x", 0, 1, 4, 0, "u", nullptr);
        CHECK(g_chunk_reports.size() == 1);
        png_set_sCAL_s(png, info, 1, "2.5", "3.5");
        CHECK(info->scal_unit == 1 &&
              std::strcmp(info->scal_s_width, "2.5") == 0 &&
              (info->valid & 0x4000));
        bool threw = false;
        try {
            png_set_sCAL_s(png, info, 3, "1", "1");
        } catch (const PngError&) {
            threw = true;
        }
        CHECK(threw);
        png_set_sCAL(png, info, 2, 1.5, 2.5);
        CHECK(info->scal_unit == 2);
        png_set_sCAL_fixed(png, info, 1, 150000, 250000);
        CHECK(std::strcmp(info->scal_s_height, "2.50000") == 0);
        g_warnings.clear();
        png_set_sCAL(png, info, 1, -1.0, 1.0);
        CHECK(g_warnings.size() == 1);
    }
    // iCCP
    {
        auto* png = NewPng();
        auto* info = NewInfo();
        g_colorspace_ret = 1;
        png_byte profile[3] = {9, 9, 9};
        g_app_errors.clear();
        png_set_iCCP(png, info, "prof", 1, profile, 3);
        CHECK(g_app_errors.size() == 1); // continues despite bad method
        CHECK(std::strcmp(info->iccp_name, "prof") == 0 &&
              info->iccp_proflen == 3 && (info->valid & 0x1000));
        g_colorspace_ret = 0;
        png_set_iCCP(png, info, "other", 0, profile, 3);
        CHECK(std::strcmp(info->iccp_name, "prof") == 0);
        g_colorspace_ret = 1;
    }
    // text_2: plain, iTXt, empty-text compression quirk, skip
    {
        auto* png = NewPng();
        auto* info = NewInfo();
        png_text src[3] = {};
        char key[] = "Title";
        char val[] = "Hello";
        src[0].compression = -1;
        src[0].key = key;
        src[0].text = val;
        src[1].key = nullptr; // skipped
        char key2[] = "Desc";
        char lang[] = "en";
        char lang_key[] = "Description";
        src[2].compression = 1;
        src[2].key = key2;
        src[2].text = val;
        src[2].lang = lang;
        src[2].lang_key = lang_key;
        CHECK(png_set_text_2(png, info, src, 3) == 0);
        CHECK(info->num_text == 2 && info->max_text == 8);
        CHECK(std::strcmp(info->text[0].text, "Hello") == 0 &&
              info->text[0].text_length == 5 &&
              info->text[0].lang == nullptr);
        CHECK(std::strcmp(info->text[1].lang, "en") == 0 &&
              std::strcmp(info->text[1].lang_key, "Description") == 0 &&
              info->text[1].itxt_length == 5);
        png_text empty = {};
        empty.compression = 0;
        empty.key = key;
        empty.text = nullptr;
        CHECK(png_set_text_2(png, info, &empty, 1) == 0);
        CHECK(info->text[2].compression == -1);
        png_set_text(png, info, src, 1);
        CHECK(info->num_text == 4);
    }
    // tIME validation + mode suppression
    {
        auto* png = NewPng();
        auto* info = NewInfo();
        png_time t{2026, 12, 17, 9, 30, 60, 0};
        png_set_tIME(png, info, &t);
        CHECK(info->mod_time.year == 2026 && (info->valid & 0x200));
        png_time bad{2026, 13, 1, 0, 0, 0, 0};
        g_warnings.clear();
        png_set_tIME(png, info, &bad);
        CHECK(g_warnings.size() == 1 && info->mod_time.month == 12);
        png->mode = 0x200;
        png_time t2{2027, 1, 1, 0, 0, 0, 0};
        png_set_tIME(png, info, &t2);
        CHECK(info->mod_time.year == 2026);
    }
    // tRNS
    {
        auto* png = NewPng();
        auto* info = NewInfo();
        info->bit_depth = 8;
        info->color_type = 3;
        png_byte alpha[3] = {0, 128, 255};
        png_set_tRNS(png, info, alpha, 3, nullptr);
        CHECK(info->num_trans == 3 && info->trans_alpha[1] == 128 &&
              png->trans_alpha == info->trans_alpha &&
              (info->valid & 0x10));
        info->color_type = 2;
        png_color_16 tc{0, 300, 0, 0, 0};
        g_warnings.clear();
        png_set_tRNS(png, info, nullptr, 1, &tc);
        CHECK(g_warnings.size() == 1 && info->num_trans == 1 &&
              info->trans_color.red == 300);
    }
    // sPLT incl. invalid-entry retry quirk
    {
        auto* png = NewPng();
        auto* info = NewInfo();
        png_sPLT_entry entries[2] = {{1, 2, 3, 4, 5}, {6, 7, 8, 9, 10}};
        char name[] = "pal";
        png_sPLT_t src{ name, 8, {}, entries, 2, {} };
        png_set_sPLT(png, info, &src, 1);
        CHECK(info->splt_palettes_num == 1 &&
              info->splt_palettes[0].entries[1].frequency == 10 &&
              (info->valid & 0x2000));
        png_sPLT_t bad{ nullptr, 8, {}, entries, 1, {} };
        g_app_errors.clear();
        png_set_sPLT(png, info, &bad, 2);
        CHECK(g_app_errors.size() == 2); // retried, not skipped
        CHECK(info->splt_palettes_num == 1);
    }
    // unknown chunks + location normalisation
    {
        auto* png = NewPng();
        auto* info = NewInfo();
        png_unknown_chunk uc{};
        std::memcpy(uc.name, "abCD", 4);
        png_byte data[2] = {7, 7};
        uc.data = data;
        uc.size = 2;
        uc.location = 0xb; // highest bit -> 8
        png_set_unknown_chunks(png, info, &uc, 1);
        CHECK(info->unknown_chunks_num == 1 &&
              info->unknown_chunks[0].location == 8 &&
              info->unknown_chunks[0].name[4] == 0 &&
              info->unknown_chunks[0].data[0] == 7);
        png_set_unknown_chunk_location(png, info, 0, 3); // -> 2
        CHECK(info->unknown_chunks[0].location == 2);
        g_app_errors.clear();
        png_set_unknown_chunk_location(png, info, 0, 4); // &0xb==0 -> 1
        CHECK(g_app_errors.size() == 1 &&
              info->unknown_chunks[0].location == 1);
        png_set_unknown_chunk_location(png, info, 5, 1); // out of range
    }
    // permit_mng / keep_unknown_chunks
    {
        auto* png = NewPng();
        CHECK(png_permit_mng_features(png, 0xff) == 5);
        CHECK(png->mng_features_permitted == 5);
        CHECK(png_permit_mng_features(nullptr, 5) == 0);
        png_set_keep_unknown_chunks(png, 2, nullptr, -1);
        CHECK(png->unknown_default == 2 && png->num_chunk_list == 18);
        const png_byte list[5] = {'b', 'K', 'G', 'D', 0};
        png_set_keep_unknown_chunks(png, 0, list, 1); // drop bKGD
        CHECK(png->num_chunk_list == 17);
        const png_byte list2[5] = {'x', 'y', 'Z', 'z', 0};
        png_set_keep_unknown_chunks(png, 3, list2, 1);
        CHECK(png->num_chunk_list == 18);
        g_app_errors.clear();
        png_set_keep_unknown_chunks(png, 4, list2, 1);
        CHECK(g_app_errors.size() == 1);
    }
    // rows / compression buffer / limits / benign / index
    {
        auto* png = NewPng();
        auto* info = NewInfo();
        png_byte* rows[2] = {nullptr, nullptr};
        png_set_rows(png, info, rows);
        CHECK(info->row_pointers == rows && (info->valid & 0x8000));
        int dummy = 0;
        auto fn = reinterpret_cast<png_user_chunk_ptr>(&dummy);
        png_set_read_user_chunk_fn(png, &dummy, fn);
        CHECK(png->user_chunk_ptr == &dummy &&
              png->read_user_chunk_fn == fn);
        png_set_compression_buffer_size(png, 8192);
        CHECK(png->zbuffer_size == 8192 &&
              g_free_buffer_list_calls == 1);
        g_warnings.clear();
        png_set_compression_buffer_size(png, 5);
        CHECK(g_warnings.size() == 1 && png->zbuffer_size == 8192);
        png->mode = 0x8000;
        png_set_compression_buffer_size(png, 4096);
        CHECK(png->IDAT_read_size == 4096);
        bool threw = false;
        try {
            png_set_compression_buffer_size(png, 0);
        } catch (const PngError&) {
            threw = true;
        }
        CHECK(threw);
        png_set_user_limits(png, 100, 200);
        png_set_chunk_cache_max(png, 50);
        png_set_chunk_malloc_max(png, 123456789);
        CHECK(png->user_width_max == 100 && png->user_height_max == 200 &&
              png->user_chunk_cache_max == 50 &&
              png->user_chunk_malloc_max == 123456789);
        png_set_benign_errors(png, 1);
        CHECK((png->flags & 0x700000) == 0x700000);
        png_set_benign_errors(png, 0);
        CHECK((png->flags & 0x700000) == 0);
        png_set_check_for_invalid_index(png, 1);
        CHECK(png->num_palette_max == 0);
        png_set_check_for_invalid_index(png, 0);
        CHECK(png->num_palette_max == -1);
    }
    // check_keyword
    {
        auto* png = NewPng();
        char out[128];
        CHECK(png_check_keyword(png, "Title", out) == 5 &&
              std::strcmp(out, "Title") == 0);
        CHECK(png_check_keyword(png, "  a  b  ", out) == 3 &&
              std::strcmp(out, "a b") == 0);
        CHECK(png_check_keyword(png, nullptr, out) == 0 && out[0] == '\0');
        CHECK(png_check_keyword(png, "   ", out) == 0);
        g_formatted.clear();
        const char bad[] = {'a', 1, 'b', '\0'};
        CHECK(png_check_keyword(png, bad, out) == 3 &&
              std::strcmp(out, "a b") == 0 && g_bad_char == 1 &&
              !g_formatted.empty());
        std::string long_kw(100, 'x');
        g_warnings.clear();
        CHECK(png_check_keyword(png, long_kw.c_str(), out) == 79 &&
              g_warnings.size() == 1);
    }

    if (g_failures == 0)
        std::printf("all L15 libpng tests passed\n");
    return g_failures == 0 ? 0 : 1;
}
