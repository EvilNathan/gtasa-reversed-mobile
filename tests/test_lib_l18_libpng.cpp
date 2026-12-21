// Tes host L18_libpng. Stub externals HANYA di file ini.
#undef NDEBUG
#include "../source/library/libpng/L18PngRead.h"

#include <cassert>
#include <cmath>
#include <csetjmp>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#define CHECK(cond) assert(cond)

// Tabel sRGB hasil hitung (pendekatan tabel asli binary).
extern "C" const png_uint_16 png_sRGB_table[256] = {0, 20, 40, 60, 80, 99, 119, 139, 159, 179, 199, 219, 241, 264, 288, 313, 340, 367, 396, 427, 458, 491, 526, 562, 599, 637, 677, 718, 761, 805, 851, 898, 947, 997, 1048, 1101, 1156, 1212, 1270, 1330, 1391, 1453, 1517, 1583, 1651, 1720, 1790, 1863, 1937, 2013, 2090, 2170, 2250, 2333, 2418, 2504, 2592, 2681, 2773, 2866, 2961, 3058, 3157, 3258, 3360, 3464, 3570, 3678, 3788, 3900, 4014, 4129, 4247, 4366, 4488, 4611, 4736, 4864, 4993, 5124, 5257, 5392, 5530, 5669, 5810, 5953, 6099, 6246, 6395, 6547, 6700, 6856, 7014, 7174, 7335, 7500, 7666, 7834, 8004, 8177, 8352, 8528, 8708, 8889, 9072, 9258, 9445, 9635, 9828, 10022, 10219, 10417, 10619, 10822, 11028, 11235, 11446, 11658, 11873, 12090, 12309, 12530, 12754, 12980, 13209, 13440, 13673, 13909, 14146, 14387, 14629, 14874, 15122, 15371, 15623, 15878, 16135, 16394, 16656, 16920, 17187, 17456, 17727, 18001, 18277, 18556, 18837, 19121, 19407, 19696, 19987, 20281, 20577, 20876, 21177, 21481, 21787, 22096, 22407, 22721, 23038, 23357, 23678, 24002, 24329, 24658, 24990, 25325, 25662, 26001, 26344, 26688, 27036, 27386, 27739, 28094, 28452, 28813, 29176, 29542, 29911, 30282, 30656, 31033, 31412, 31794, 32179, 32567, 32957, 33350, 33745, 34143, 34544, 34948, 35355, 35764, 36176, 36591, 37008, 37429, 37852, 38278, 38706, 39138, 39572, 40009, 40449, 40891, 41337, 41785, 42236, 42690, 43147, 43606, 44069, 44534, 45002, 45473, 45947, 46423, 46903, 47385, 47871, 48359, 48850, 49344, 49841, 50341, 50844, 51349, 51858, 52369, 52884, 53401, 53921, 54445, 54971, 55500, 56032, 56567, 57105, 57646, 58190, 58737, 59287, 59840, 60396, 60955, 61517, 62082, 62650, 63221, 63795, 64372, 64952, 65535};
extern "C" const png_uint_16 png_sRGB_base[512] = {0, 1536, 3328, 4608, 5632, 6400, 7168, 7936, 8704, 9216, 9728, 10240, 10752, 11264, 11776, 12288, 12800, 13056, 13568, 13824, 14336, 14592, 15104, 15360, 15616, 16128, 16384, 16640, 16896, 17152, 17664, 17920, 18176, 18432, 18688, 18944, 19200, 19456, 19712, 19968, 20224, 20480, 20736, 20992, 21248, 21504, 21760, 22016, 22016, 22272, 22528, 22784, 23040, 23296, 23552, 23552, 23808, 24064, 24320, 24320, 24576, 24832, 25088, 25344, 25344, 25600, 25856, 25856, 26112, 26368, 26624, 26624, 26880, 27136, 27136, 27392, 27648, 27648, 27904, 28160, 28160, 28416, 28672, 28672, 28928, 28928, 29184, 29440, 29440, 29696, 29952, 29952, 30208, 30208, 30464, 30720, 30720, 30976, 30976, 31232, 31232, 31488, 31744, 31744, 32000, 32000, 32256, 32256, 32512, 32512, 32768, 32768, 33024, 33280, 33280, 33536, 33536, 33792, 33792, 34048, 34048, 34304, 34304, 34560, 34560, 34816, 34816, 35072, 35072, 35328, 35328, 35584, 35584, 35840, 35840, 36096, 36096, 36352, 36352, 36352, 36608, 36608, 36864, 36864, 37120, 37120, 37376, 37376, 37632, 37632, 37888, 37888, 37888, 38144, 38144, 38400, 38400, 38656, 38656, 38912, 38912, 38912, 39168, 39168, 39424, 39424, 39680, 39680, 39680, 39936, 39936, 40192, 40192, 40192, 40448, 40448, 40704, 40704, 40704, 40960, 40960, 41216, 41216, 41216, 41472, 41472, 41728, 41728, 41728, 41984, 41984, 42240, 42240, 42240, 42496, 42496, 42752, 42752, 42752, 43008, 43008, 43008, 43264, 43264, 43520, 43520, 43520, 43776, 43776, 43776, 44032, 44032, 44288, 44288, 44288, 44544, 44544, 44544, 44800, 44800, 44800, 45056, 45056, 45312, 45312, 45312, 45568, 45568, 45568, 45824, 45824, 45824, 46080, 46080, 46080, 46336, 46336, 46336, 46592, 46592, 46592, 46848, 46848, 47104, 47104, 47104, 47360, 47360, 47360, 47616, 47616, 47616, 47872, 47872, 47872, 48128, 48128, 48128, 48384, 48384, 48384, 48384, 48640, 48640, 48640, 48896, 48896, 48896, 49152, 49152, 49152, 49408, 49408, 49408, 49664, 49664, 49664, 49920, 49920, 49920, 50176, 50176, 50176, 50176, 50432, 50432, 50432, 50688, 50688, 50688, 50944, 50944, 50944, 51200, 51200, 51200, 51200, 51456, 51456, 51456, 51712, 51712, 51712, 51968, 51968, 51968, 51968, 52224, 52224, 52224, 52480, 52480, 52480, 52480, 52736, 52736, 52736, 52992, 52992, 52992, 53248, 53248, 53248, 53248, 53504, 53504, 53504, 53760, 53760, 53760, 53760, 54016, 54016, 54016, 54272, 54272, 54272, 54272, 54528, 54528, 54528, 54528, 54784, 54784, 54784, 55040, 55040, 55040, 55040, 55296, 55296, 55296, 55296, 55552, 55552, 55552, 55808, 55808, 55808, 55808, 56064, 56064, 56064, 56064, 56320, 56320, 56320, 56576, 56576, 56576, 56576, 56832, 56832, 56832, 56832, 57088, 57088, 57088, 57088, 57344, 57344, 57344, 57344, 57600, 57600, 57600, 57856, 57856, 57856, 57856, 58112, 58112, 58112, 58112, 58368, 58368, 58368, 58368, 58624, 58624, 58624, 58624, 58880, 58880, 58880, 58880, 59136, 59136, 59136, 59136, 59392, 59392, 59392, 59392, 59648, 59648, 59648, 59648, 59904, 59904, 59904, 59904, 60160, 60160, 60160, 60160, 60416, 60416, 60416, 60416, 60672, 60672, 60672, 60672, 60928, 60928, 60928, 60928, 60928, 61184, 61184, 61184, 61184, 61440, 61440, 61440, 61440, 61696, 61696, 61696, 61696, 61952, 61952, 61952, 61952, 62208, 62208, 62208, 62208, 62208, 62464, 62464, 62464, 62464, 62720, 62720, 62720, 62720, 62976, 62976, 62976, 62976, 62976, 63232, 63232, 63232, 63232, 63488, 63488, 63488, 63488, 63744, 63744, 63744, 63744, 63744, 64000, 64000, 64000, 64000, 64256, 64256, 64256, 64256, 64256, 64512, 64512, 64512, 64512, 64768, 64768, 64768, 64768, 64768, 65024, 65024, 65024, 65024, 65280, 65280, 65280, 65280};
extern "C" const png_byte png_sRGB_delta[512] = {192, 224, 160, 128, 96, 96, 96, 96, 64, 64, 64, 64, 64, 64, 64, 64, 32, 64, 32, 64, 32, 64, 32, 32, 64, 32, 32, 32, 32, 64, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 0, 32, 32, 32, 32, 32, 32, 0, 32, 32, 32, 0, 32, 32, 32, 32, 0, 32, 32, 0, 32, 32, 32, 0, 32, 32, 0, 32, 32, 0, 32, 32, 0, 32, 32, 0, 32, 0, 32, 32, 0, 32, 32, 0, 32, 0, 32, 32, 0, 32, 0, 32, 0, 32, 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 32, 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 0, 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 32, 0, 0, 32, 0, 32, 0, 32, 0, 32, 0, 0, 32, 0, 32, 0, 32, 0, 0, 32, 0, 32, 0, 0, 32, 0, 32, 0, 0, 32, 0, 32, 0, 0, 32, 0, 32, 0, 0, 32, 0, 32, 0, 0, 32, 0, 32, 0, 0, 32, 0, 0, 32, 0, 32, 0, 0, 32, 0, 0, 32, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 0, 32, 0, 0, 32, 0, 0, 0, 32, 0, 0, 32, 0, 0, 32, 0, 0, 0, 32, 0, 0, 32, 0, 0, 0, 32, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 0, 32, 0, 0, 0, 32, 0, 0, 0, 0};


static std::vector<std::string> g_calls;
static std::vector<std::pair<png_uint_32, png_uint_32>> g_chunks;
static size_t g_chunk_idx = 0;
static int g_handling = 0;
static std::vector<std::vector<png_byte>> g_idat_rows;
static size_t g_idat_idx = 0;
static bool g_malloc_warn_fail = false;
static int g_channels = 2;

static png_uint_32 ChunkName(const char* s) {
    return (png_uint_32(png_byte(s[0])) << 24) |
           (png_uint_32(png_byte(s[1])) << 16) |
           (png_uint_32(png_byte(s[2])) << 8) | png_uint_32(png_byte(s[3]));
}

extern "C" {
png_structp png_create_png_struct(png_const_charp, png_voidp error_ptr,
                                  png_error_ptr error_fn,
                                  png_error_ptr warning_fn, png_voidp,
                                  png_malloc_ptr, png_free_ptr) {
    auto* p = static_cast<png_structp>(std::calloc(1, sizeof(png_struct_def)));
    p->error_ptr = error_ptr;
    p->error_fn = error_fn;
    p->warning_fn = warning_fn;
    return p;
}
void png_destroy_png_struct(png_structp p) { std::free(p); }
png_infop png_create_info_struct(png_const_structp) {
    return static_cast<png_infop>(std::calloc(1, sizeof(png_info_def)));
}
void png_destroy_info_struct(png_const_structp, png_infop* pp) {
    if (pp != nullptr) { std::free(*pp); *pp = nullptr; }
}
void png_free_data(png_const_structp, png_infop, png_uint_32, int) {
    g_calls.push_back("free_data");
}
void png_zfree(png_structp, png_voidp p) { std::free(p); }
int png_chunk_unknown_handling(png_const_structp, png_uint_32) {
    return g_handling;
}
png_fixed_point png_reciprocal(png_fixed_point g) {
    return g == 0 ? 0 : png_fixed_point(10000000000LL / g);
}
int png_gamma_significant(png_fixed_point g) {
    return g > 0 && (g < 95000 || g > 105000);
}
png_uint_16 png_gamma_16bit_correct(unsigned int v, png_fixed_point g) {
    double r = std::pow(v / 65535.0, g / 100000.0) * 65535.0;
    return png_uint_16(r + 0.5);
}
void png_destroy_gamma_table(png_structp) { g_calls.push_back("destroy_gamma"); }
int png_image_error(png_imagep image, png_const_charp msg) {
    std::strncpy(image->message, msg, 63);
    image->message[63] = '\0';
    image->warning_or_error |= 2;
    return 0;
}
void png_image_free(png_imagep image) {
    if (image->opaque != nullptr) {
        std::free(image->opaque->png_ptr);
        std::free(image->opaque->info_ptr);
        // control tidak dibebaskan stub (sebagian tes memakai stack)
        image->opaque = nullptr;
    }
}
png_size_t png_get_rowbytes(png_const_structp, png_const_infop info) {
    return info->rowbytes;
}
png_byte png_get_channels(png_const_structp, png_const_infop) {
    return png_byte(g_channels);
}
png_voidp png_malloc(png_const_structp, png_size_t n) {
    return std::malloc(n != 0 ? n : 1);
}
void png_free(png_const_structp, png_voidp p) { std::free(p); }
png_voidp png_malloc_warn(png_const_structp, png_size_t n) {
    return g_malloc_warn_fail ? nullptr : std::malloc(n);
}
int png_muldiv(png_int_32* out, png_int_32 a, png_int_32 b, png_int_32 c) {
    *out = png_int_32(std::int64_t(a) * b / c);
    return 1;
}
void png_set_read_fn(png_structp p, png_voidp io, png_rw_ptr fn) {
    p->io_ptr = io;
    p->read_data_fn = fn;
}
void png_set_alpha_mode_fixed(png_structp, int mode, png_fixed_point g) {
    g_calls.push_back("alpha_mode:" + std::to_string(mode) + ":" +
                      std::to_string(g));
}
void png_set_background_fixed(png_structp, png_const_color_16p, int, int,
                              png_fixed_point) {
    g_calls.push_back("background_fixed");
}
void png_set_scale_16(png_structp) { g_calls.push_back("scale_16"); }
void png_set_strip_16(png_structp) { g_calls.push_back("strip_16"); }
void png_set_strip_alpha(png_structp) { g_calls.push_back("strip_alpha"); }
void png_set_expand(png_structp) { g_calls.push_back("expand"); }
void png_set_tRNS_to_alpha(png_structp) { g_calls.push_back("tRNS_to_alpha"); }
void png_set_expand_16(png_structp) { g_calls.push_back("expand_16"); }
void png_set_gray_to_rgb(png_structp) { g_calls.push_back("gray_to_rgb"); }
void png_set_rgb_to_gray_fixed(png_structp, int, png_fixed_point,
                               png_fixed_point) {
    g_calls.push_back("rgb_to_gray");
}
void png_read_transform_info(png_structp p, png_infop info) {
    info->color_type = p->color_type;
    info->bit_depth = p->bit_depth;
    info->width = p->width;
    info->height = p->height;
    g_calls.push_back("transform_info");
}
void png_do_read_transformations(png_structp, png_row_info*) {
    g_calls.push_back("transformations");
}
void png_read_sig(png_structp, png_infop) { g_calls.push_back("read_sig"); }
png_uint_32 png_read_chunk_header(png_structp p) {
    auto chunk = g_chunks[g_chunk_idx++];
    p->chunk_name = chunk.first;
    return chunk.second;
}
int png_crc_finish(png_structp, png_uint_32) {
    g_calls.push_back("crc_finish");
    return 0;
}
#define HANDLER(name)                                              \
    void png_handle_##name(png_structp p, png_infop, png_uint_32) { \
        g_calls.push_back(#name);                                  \
        if (std::string(#name) == "IHDR") p->mode |= 1;            \
        if (std::string(#name) == "PLTE") p->mode |= 2;            \
        if (std::string(#name) == "IEND") p->mode |= 0x10;         \
    }
HANDLER(IHDR) HANDLER(PLTE) HANDLER(IEND) HANDLER(gAMA) HANDLER(sBIT)
HANDLER(cHRM) HANDLER(sRGB) HANDLER(iCCP) HANDLER(tRNS) HANDLER(bKGD)
HANDLER(hIST) HANDLER(eXIf) HANDLER(pHYs) HANDLER(oFFs) HANDLER(pCAL)
HANDLER(sCAL) HANDLER(tIME) HANDLER(tEXt) HANDLER(zTXt) HANDLER(iTXt)
HANDLER(sPLT)
void png_handle_unknown(png_structp, png_infop, png_uint_32, int handling) {
    g_calls.push_back("unknown:" + std::to_string(handling));
}
void png_combine_row(png_const_structp p, png_bytep dst, int) {
    std::memcpy(dst, p->row_buf + 1, p->rowbytes);
}
void png_do_read_interlace(png_row_info*, png_bytep, int) {
    g_calls.push_back("do_interlace");
}
void png_read_filter_row(png_structp, png_row_info*, png_bytep,
                         png_const_bytep, int) {
    g_calls.push_back("filter_row");
}
void png_read_IDAT_data(png_structp, png_bytep buf, png_size_t n) {
    auto& row = g_idat_rows[g_idat_idx++];
    std::memcpy(buf, row.data(), n < row.size() ? n : row.size());
}
void png_read_finish_IDAT(png_structp) { g_calls.push_back("finish_IDAT"); }
void png_read_finish_row(png_structp p) { p->row_number++; }
void png_read_start_row(png_structp p) {
    p->flags |= 0x40;
    g_calls.push_back("start_row");
}
void png_set_bgr(png_structp) { g_calls.push_back("bgr"); }
void png_set_swap(png_structp) { g_calls.push_back("swap"); }
void png_set_packing(png_structp) { g_calls.push_back("packing"); }
void png_set_packswap(png_structp) { g_calls.push_back("packswap"); }
void png_set_shift(png_structp, png_const_color_8p) {
    g_calls.push_back("shift");
}
void png_set_benign_errors(png_structp, int) {
    g_calls.push_back("benign_errors");
}
void png_set_keep_unknown_chunks(png_structp, int, png_const_bytep, int) {
    g_calls.push_back("keep_unknown");
}
int png_set_interlace_handling(png_structp p) {
    if (p->interlaced != 0) {
        p->transformations |= 2;
        return 7;
    }
    return 1;
}
void png_set_add_alpha(png_structp, unsigned int, int) {
    g_calls.push_back("add_alpha");
}
void png_set_swap_alpha(png_structp) { g_calls.push_back("swap_alpha"); }
void png_set_invert_alpha(png_structp) { g_calls.push_back("invert_alpha"); }
void png_set_invert_mono(png_structp) { g_calls.push_back("invert_mono"); }
int inflateEnd(void*) { return 0; }
}  // extern "C"

static bool Called(const std::string& name) {
    for (auto& c : g_calls)
        if (c == name) return true;
    return false;
}
static std::jmp_buf g_jmp;
static std::string g_last_msg;
static void CaptureError(png_structp, png_const_charp msg) {
    g_last_msg = msg != nullptr ? msg : "";
    std::longjmp(g_jmp, 1);
}
static void CaptureWarning(png_structp, png_const_charp msg) {
    g_last_msg = msg != nullptr ? msg : "";
}
static png_struct_def* NewPng() {
    auto* p = static_cast<png_struct_def*>(
        std::calloc(1, sizeof(png_struct_def)));
    p->error_fn = CaptureError;
    p->warning_fn = CaptureWarning;
    return p;
}

int main() {
    // --- safecat / format_number ---
    char buf[64];
    CHECK(png_safecat(buf, sizeof(buf), 0, "abc") == 3);
    CHECK(std::string(buf) == "abc");
    CHECK(png_safecat(buf, 4, 3, "xyz") == 3);
    CHECK(png_safecat(nullptr, 4, 0, "x") == 0);
    char num[24];
    CHECK(std::string(png_format_number(num, num + 24, 1, 42)) == "42");
    CHECK(std::string(png_format_number(num, num + 24, 2, 5)) == "05");
    CHECK(std::string(png_format_number(num, num + 24, 3, 255)) == "FF");
    CHECK(std::string(png_format_number(num, num + 24, 4, 10)) == "0A");
    CHECK(std::string(png_format_number(num, num + 24, 5, 45455)) == ".45455");
    CHECK(std::string(png_format_number(num, num + 24, 5, 100000)) == "1");
    CHECK(std::string(png_format_number(num, num + 24, 5, 0)) == "0");
    CHECK(std::string(png_format_number(num, num + 24, 9, 123)) == "");

    // --- warning '#' quirk ---
    auto* png = NewPng();
    png_warning(png, "#12 something bad");
    CHECK(g_last_msg == " something bad");
    png_warning(png, "plain");
    CHECK(g_last_msg == "plain");
    png_warning(png, "#abcdefghijklmnop rest");
    CHECK(g_last_msg == "op rest");  // offset 15

    // --- warning parameters + formatted ---
    char params[8][32] = {};
    png_warning_parameter(params, 1, "hello");
    png_warning_parameter_unsigned(params, 2, 1, 42);
    png_warning_parameter_signed(params, 3, 1, -7);
    png_warning_parameter(params, 9, "ignored");
    png_formatted_warning(png, params, "@1 @2 @3 @9");
    CHECK(g_last_msg == "hello 42 -7 @9");

    // --- format_buffer ---
    png->chunk_name = ChunkName("IHDR");
    char fbuf[200];
    png_format_buffer(png, fbuf, "msg");
    CHECK(std::string(fbuf) == "IHDR: msg");
    png->chunk_name = 0x01414243;
    png_format_buffer(png, fbuf, nullptr);
    CHECK(std::string(fbuf) == "[01]ABC: ");

    // --- benign/app flags ---
    png->mode = 0x8000;
    png->chunk_name = ChunkName("tEXt");
    png->flags = 0x100000;
    png_benign_error(png, "oops");
    CHECK(g_last_msg == "tEXt: oops");
    png->flags = 0x200000;
    png_app_warning(png, "app warn");
    CHECK(g_last_msg == "app warn");
    png->flags = 0x400000;
    png_app_error(png, "app err");
    CHECK(g_last_msg == "app err");
    png->flags = 0;
    if (setjmp(g_jmp) == 0) {
        png_app_error(png, "fatal app");
        CHECK(false);
    }
    CHECK(g_last_msg == "fatal app");
    png->flags = 0x100000;
    png_chunk_report(png, "rep", 2);
    CHECK(g_last_msg == "tEXt: rep");
    if (setjmp(g_jmp) == 0) {
        png_fixed_error(png, "png_muldiv");
        CHECK(false);
    }
    CHECK(g_last_msg == "fixed point overflow in png_muldiv");

    // --- set_error_fn/get_error_ptr/longjmp ---
    int dummy = 0;
    png_set_error_fn(png, &dummy, CaptureError, CaptureWarning);
    CHECK(png_get_error_ptr(png) == &dummy);
    CHECK(png_get_error_ptr(nullptr) == nullptr);
    void* jb = png_set_longjmp_fn(
        png, reinterpret_cast<png_longjmp_ptr>(&std::longjmp), 0x100);
    CHECK(jb == png);
    CHECK(png_set_longjmp_fn(png, nullptr, 0x80) == nullptr);
    CHECK(g_last_msg == "Application jmp_buf size changed");
    png_free_jmpbuf(png);
    CHECK(png->jmp_buf_ptr == nullptr && png->longjmp_fn == nullptr);
    jb = png_set_longjmp_fn(
        png, reinterpret_cast<png_longjmp_ptr>(&std::longjmp), 0x200);
    CHECK(jb != nullptr && jb != png);
    png_free_jmpbuf(png);
    CHECK(png->jmp_buf_ptr == nullptr);
    std::free(png);

    // --- safe warning/error/execute ---
    png_image_def image{};
    image.version = 1;
    png_control control{};
    image.opaque = &control;
    png = NewPng();
    png->error_ptr = &image;
    control.png_ptr = png;
    png_safe_warning(png, "first warn");
    CHECK(image.warning_or_error == 1);
    CHECK(std::string(image.message) == "first warn");
    png_safe_warning(png, "second");
    CHECK(std::string(image.message) == "first warn");
    auto boom = [](png_voidp arg) -> int {
        png_safe_error(static_cast<png_structp>(arg), "boom msg");
        return 1;
    };
    auto okfn = [](png_voidp) -> int { return 7; };
    CHECK(png_safe_execute(&image, okfn, nullptr) == 7);
    image.warning_or_error = 0;
    CHECK(png_safe_execute(&image, boom, png) == 0);
    CHECK(image.warning_or_error == 2);
    CHECK(std::string(image.message) == "boom msg");
    // png sudah dibebaskan png_image_free stub; opaque nullptr.
    CHECK(image.opaque == nullptr);

    // --- create read struct ---
    g_calls.clear();
    png = png_create_read_struct("1.6.34", nullptr, CaptureError,
                                 CaptureWarning);
    CHECK(png != nullptr && png->mode == 0x8000);
    CHECK(png->IDAT_read_size == 0x2000);
    CHECK((png->flags & 0x300000) == 0x300000);
    auto* info = static_cast<png_info_def*>(
        std::calloc(1, sizeof(png_info_def)));

    // --- read_info dispatch ---
    g_chunks = {{ChunkName("IHDR"), 13}, {ChunkName("gAMA"), 4},
                {ChunkName("PLTE"), 6},  {ChunkName("IDAT"), 100}};
    g_chunk_idx = 0;
    g_handling = 0;
    png->color_type = 3;
    png_read_info(png, info);
    CHECK(Called("read_sig") && Called("IHDR") && Called("gAMA") &&
          Called("PLTE"));
    CHECK(png->idat_size == 100);
    // handling nonzero: idat_size=0 quirk
    g_chunks = {{ChunkName("IHDR"), 13}, {ChunkName("IDAT"), 50}};
    g_chunk_idx = 0;
    g_handling = 1;
    png->mode = 0x8000;
    png->color_type = 2;
    png_read_info(png, info);
    CHECK(Called("unknown:1"));
    CHECK(png->idat_size == 0);
    g_handling = 0;

    // --- read_end + dot quirk ---
    png->mode = 0x8000 | 0x2000;
    png->flags = 0x100000;
    png->color_type = 2;
    g_chunks = {{ChunkName("IDAT"), 10}, {ChunkName("IEND"), 0}};
    g_chunk_idx = 0;
    g_calls.clear();
    png_read_end(png, info);
    CHECK(Called("finish_IDAT") && Called("crc_finish") && Called("IEND"));
    CHECK(g_last_msg == "IDAT: ..Too many IDATs found");

    // --- read_row dasar + MNG ---
    png->flags = 0x40;
    png->mode = 0x8000 | 4;
    png->width = png->iwidth = 2;
    png->height = 1;
    png->color_type = 2;
    png->bit_depth = 8;
    png->channels = 3;
    png->pixel_depth = 24;
    png->maximum_pixel_depth = 32;
    png->transformed_pixel_depth = 0;
    png->transformations = 0;
    png->interlaced = 0;
    png->rowbytes = 6;
    png_byte row_buf[16] = {}, prev_row[16] = {};
    png->row_buf = row_buf;
    png->prev_row = prev_row;
    g_idat_rows = {{0, 10, 20, 30, 40, 50, 60}};
    g_idat_idx = 0;
    png_byte out_row[6] = {};
    png_read_row(png, out_row, nullptr);
    CHECK(out_row[0] == 10 && out_row[5] == 60);
    // MNG: R+=G, B+=G
    png->mng_features_permitted = 4;
    png->filter_type = 64;
    png->transformed_pixel_depth = 24;
    g_idat_rows = {{0, 10, 20, 30, 40, 50, 60}};
    g_idat_idx = 0;
    png_read_row(png, out_row, nullptr);
    CHECK(out_row[0] == 30 && out_row[1] == 20 && out_row[2] == 50);
    CHECK(out_row[3] == 90 && out_row[5] == 110);
    png->mng_features_permitted = 0;
    png->filter_type = 0;

    // --- read_rows/read_image/update/start/status ---
    png_byte* rows[1] = {out_row};
    g_idat_rows = {{0, 1, 2, 3, 4, 5, 6}};
    g_idat_idx = 0;
    png_read_rows(png, rows, nullptr, 1);
    CHECK(out_row[0] == 1);
    g_idat_rows = {{0, 7, 8, 9, 10, 11, 12}};
    g_idat_idx = 0;
    png_read_image(png, rows);
    CHECK(out_row[0] == 7);
    png->flags = 0;
    g_calls.clear();
    png_read_update_info(png, info);
    CHECK(Called("start_row") && Called("transform_info"));
    png->flags = 0;
    png_start_read_image(png);
    CHECK((png->flags & 0x40) != 0);
    static int status_calls = 0;
    png_set_read_status_fn(png, [](png_structp, png_uint_32, int) {
        status_calls++;
    });
    g_idat_rows = {{0, 1, 1, 1, 1, 1, 1}};
    g_idat_idx = 0;
    png_read_row(png, out_row, nullptr);
    CHECK(status_calls == 1);
    png_set_read_status_fn(png, nullptr);

    // --- read_png transforms ---
    png->flags = 0;
    png->mode = 0x8000;
    png->color_type = 2;
    info->height = 1;
    info->rowbytes = 6;
    info->row_pointers = nullptr;
    info->valid = 2;
    g_chunks = {{ChunkName("IHDR"), 13}, {ChunkName("IDAT"), 10},
                {ChunkName("IEND"), 0}};
    g_chunk_idx = 0;
    g_idat_rows = {{0, 9, 9, 9, 9, 9, 9}};
    g_idat_idx = 0;
    g_calls.clear();
    png_read_png(png, info, 0x8000 | 0x0001 | 0x0040 | 0x2000, nullptr);
    CHECK(Called("scale_16") && Called("strip_16") && Called("shift") &&
          Called("gray_to_rgb"));
    CHECK(info->row_pointers != nullptr && info->row_pointers[0][0] == 9);
    CHECK((info->valid & 0x8000) != 0);

    // --- destroy read struct ---
    png_structp png_pp = png;
    png_infop info_pp = info;
    png_destroy_read_struct(&png_pp, &info_pp, nullptr);
    CHECK(png_pp == nullptr && info_pp == nullptr);

    // --- simplified begin/header/finish (memory) ---
    std::memset(&image, 0, sizeof(image));
    image.version = 1;
    const char* fake = "not a png but stubbed";
    // read_info stub: chunk IHDR lalu IDAT; header dari png fields.
    // png fields di-set handler? create_png_struct nol; set via chunk
    // handler tidak bisa. Pakai begin lalu cek opaque; header diuji
    // terpisah di bawah dengan png manual.
    g_chunks = {{ChunkName("IHDR"), 13}, {ChunkName("IDAT"), 0}};
    g_chunk_idx = 0;
    CHECK(png_image_begin_read_from_memory(&image, fake, 21) == 1);
    CHECK(image.opaque != nullptr);
    // siapkan untuk finish direct RGB 2x1
    png = image.opaque->png_ptr;
    info = image.opaque->info_ptr;
    png->width = 2; png->height = 1; png->iwidth = 2;
    png->color_type = 2; png->bit_depth = 8; png->channels = 3;
    png->pixel_depth = 24; png->maximum_pixel_depth = 32;
    png->mode = 0x8000 | 4; png->flags = 0; png->transformations = 0;
    png->rowbytes = 6;
    info->rowbytes = 6;
    image.width = 2; image.height = 1; image.format = 2;
    png_byte rb[16] = {}, pr[16] = {};
    png->row_buf = rb; png->prev_row = pr;
    g_idat_rows = {{0, 255, 0, 0, 0, 255, 0}};
    g_idat_idx = 0;
    png_byte pixels[6] = {};
    CHECK(png_image_finish_read(&image, nullptr, pixels, 0, nullptr) == 1);
    CHECK(pixels[0] == 255 && pixels[4] == 255);
    CHECK(image.opaque == nullptr);

    // begin dari file tidak ada -> error message
    std::memset(&image, 0, sizeof(image));
    image.version = 1;
    CHECK(png_image_begin_read_from_file(&image, "/nonexistent/x.png") == 0);
    CHECK(image.warning_or_error == 2);
    // begin stdio + memory read
    std::memset(&image, 0, sizeof(image));
    image.version = 1;
    g_chunks = {{ChunkName("IHDR"), 13}, {ChunkName("IDAT"), 0}};
    g_chunk_idx = 0;
    CHECK(png_image_begin_read_from_stdio(&image, stdin) == 1);
    png_image_free(&image);
    // memory_read langsung
    png = NewPng();
    std::memset(&image, 0, sizeof(image));
    image.version = 1;
    image.opaque = &control;
    control.memory = reinterpret_cast<png_const_bytep>("hello");
    control.size = 5;
    png->io_ptr = &image;
    char dst[6] = {};
    png_image_memory_read(png, reinterpret_cast<png_bytep>(dst), 5);
    CHECK(std::string(dst, 5) == "hello" && control.size == 0);
    std::free(png);
    image.opaque = nullptr;

    // --- header manual ---
    png = NewPng();
    info = static_cast<png_info_def*>(std::calloc(1, sizeof(png_info_def)));
    std::memset(&image, 0, sizeof(image));
    image.version = 1;
    image.opaque = &control;
    control.png_ptr = png;
    control.info_ptr = info;
    png->width = 4; png->height = 3; png->color_type = 6;
    png->bit_depth = 16; png->num_trans = 0;
    g_chunks = {{ChunkName("IHDR"), 13}, {ChunkName("IDAT"), 0}};
    g_chunk_idx = 0;
    CHECK(png_image_read_header(&image) == 1);
    CHECK(image.width == 4 && image.height == 3);
    CHECK(image.format == (1 | 2 | 4));
    CHECK(image.colormap_entries == 256);
    std::free(png);
    std::free(info);
    image.opaque = nullptr;

    // --- colormap entry / make / decode_gamma ---
    png = NewPng();
    info = static_cast<png_info_def*>(std::calloc(1, sizeof(png_info_def)));
    std::memset(&image, 0, sizeof(image));
    image.version = 1;
    image.opaque = &control;
    control.png_ptr = png;
    control.info_ptr = info;
    image.format = 2 | 8;  // RGB colormap output
    png_byte cmap[256 * 3] = {};
    png_image_display display{};
    display.image = &image;
    display.colormap = cmap;
    CHECK(make_rgb_colormap(&display) == 216);
    CHECK(cmap[0] == 0 && cmap[2] == 0);
    CHECK(cmap[215 * 3] == 255 && cmap[215 * 3 + 2] == 255);
    image.format = 8;  // gray
    png_byte gcmap[256] = {};
    display.colormap = gcmap;
    display.encoding = 0;
    CHECK(make_ga_colormap(&display) == 256);
    CHECK(gcmap[0] == 0 && gcmap[230] == 255);
    png->colorspace.gamma = 45455;
    display.encoding = 0;
    CHECK(decode_gamma(&display, 128, 0) == png_sRGB_table[128]);
    CHECK(display.encoding == 1);
    CHECK(decode_gamma(&display, 10, 4) == 2570);
    CHECK(decode_gamma(&display, 10, 2) == 10);
    // entry premultiply alpha
    image.format = 2 | 8 | 1;
    png_byte acmap[256 * 4] = {};
    display.colormap = acmap;
    png_create_colormap_entry(&display, 0, 255, 0, 0, 128, 1);
    CHECK(acmap[3] == 128 && acmap[0] >= 126 && acmap[0] <= 130);

    // --- colormap palette + colormapped ---
    png->color_type = 3;
    png->bit_depth = 8;
    png->num_palette = 2;
    png->num_trans = 0;
    png_color palette[2] = {{255, 0, 0}, {0, 0, 255}};
    png->palette = palette;
    png->colorspace.gamma = 45455;
    png->colorspace.flags = 1;
    image.format = 2 | 8;
    image.colormap_entries = 256;
    display.colormap = cmap;
    display.encoding = 0;
    CHECK(png_image_read_colormap(&display) == 1);
    CHECK(display.processing == 0 && image.colormap_entries == 2);
    CHECK(cmap[0] == 255 && cmap[5] == 255);
    // colormapped processing 0 baca index
    image.width = 2; image.height = 1;
    png->width = png->iwidth = 2; png->height = 1;
    png->channels = 1; png->pixel_depth = 8; png->maximum_pixel_depth = 8;
    png->transformed_pixel_depth = 0; png->transformations = 0;
    png->flags = 0; png->mode = 0x8000 | 4; png->rowbytes = 2;
    info->rowbytes = 2;
    png_byte rb2[8] = {}, pr2[8] = {};
    png->row_buf = rb2; png->prev_row = pr2;
    display.buffer = pixels;
    display.row_stride = 2;
    g_idat_rows = {{0, 0, 1}};
    g_idat_idx = 0;
    CHECK(png_image_read_colormapped(&display) == 1);
    CHECK(pixels[0] == 0 && pixels[1] == 1);

    // --- and_map processing 3 ---
    display.processing = 3;
    image.width = 1; image.height = 1;
    png->interlaced = 0;
    png->rowbytes = 3;
    display.row_buf = rb2;
    display.first_row = pixels;
    display.row_step = 1;
    g_idat_rows = {{0, 255, 0, 0}};
    g_idat_idx = 0;
    // read_row butuh field row
    png->width = png->iwidth = 1; png->color_type = 2; png->channels = 3;
    png->pixel_depth = 24; png->maximum_pixel_depth = 32;
    png->transformed_pixel_depth = 24;
    CHECK(png_image_read_and_map(&display) == 1);
    CHECK(pixels[0] == 180);  // (5*6+0)*6+0

    // --- composite ---
    image.format = 2;
    image.width = 1; image.height = 1;
    png->color_type = 6; png->channels = 4; png->pixel_depth = 32;
    png->transformed_pixel_depth = 32; png->rowbytes = 4;
    pixels[0] = 0; pixels[1] = 0; pixels[2] = 0;
    display.first_row = pixels;
    display.row_step = 3;
    g_idat_rows = {{0, 128, 128, 128, 128}};  // premultiplied linear
    g_idat_idx = 0;
    CHECK(png_image_read_composite(&display) == 1);
    CHECK(pixels[0] > 180 && pixels[0] < 200);  // ~188 sRGB composite

    // --- background 8-bit ---
    png->transformations = 0x600000;
    g_channels = 2;
    info->bit_depth = 8;
    image.format = 0;
    png->color_type = 4; png->channels = 2; png->pixel_depth = 16;
    png->transformed_pixel_depth = 16; png->rowbytes = 2;
    png_color bg{10, 200, 30};
    display.background = &bg;
    display.first_row = pixels;
    display.row_step = 1;
    g_idat_rows = {{0, 0, 0}};
    g_idat_idx = 0;
    CHECK(png_image_read_background(&display) == 1);
    CHECK(pixels[0] == 200);  // green quirk
    display.background = nullptr;

    std::free(png);
    std::free(info);
    std::printf("ALL L18 TESTS PASSED\n");
    return 0;
}
