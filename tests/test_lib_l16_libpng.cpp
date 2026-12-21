// Tests for L16_libpng pngwrite.c. Externals stubbed here only.
#include "../source/library/libpng/L16PngWrite.h"

#include <cassert>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static bool Logged(const char* s) {
    for (auto& e : g_log)
        if (e == s) return true;
    return false;
}
static int CountLogged(const char* s) {
    int n = 0;
    for (auto& e : g_log)
        if (e == s) ++n;
    return n;
}

// sRGB tables generated to the documented formula (monotonic, exact ends).
extern "C" {
const uint16 png_sRGB_base[512] = {0, 1536, 3328, 4608, 5632, 6400, 7168, 7936, 8704, 9216, 9728, 10240, 10752, 11264, 11776, 12288, 12800, 13056, 13568, 13824, 14336, 14592, 15104, 15360, 15616, 16128, 16384, 16640, 16896, 17152, 17664, 17920, 18176, 18432, 18688, 18944, 19200, 19456, 19712, 19968, 20224, 20480, 20736, 20992, 21248, 21504, 21760, 22016, 22016, 22272, 22528, 22784, 23040, 23296, 23552, 23552, 23808, 24064, 24320, 24320, 24576, 24832, 25088, 25344, 25344, 25600, 25856, 25856, 26112, 26368, 26624, 26624, 26880, 27136, 27136, 27392, 27648, 27648, 27904, 28160, 28160, 28416, 28672, 28672, 28928, 28928, 29184, 29440, 29440, 29696, 29952, 29952, 30208, 30208, 30464, 30720, 30720, 30976, 30976, 31232, 31232, 31488, 31744, 31744, 32000, 32000, 32256, 32256, 32512, 32512, 32768, 32768, 33024, 33280, 33280, 33536, 33536, 33792, 33792, 34048, 34048, 34304, 34304, 34560, 34560, 34816, 34816, 35072, 35072, 35328, 35328, 35584, 35584, 35840, 35840, 36096, 36096, 36352, 36352, 36352, 36608, 36608, 36864, 36864, 37120, 37120, 37376, 37376, 37632, 37632, 37888, 37888, 37888, 38144, 38144, 38400, 38400, 38656, 38656, 38912, 38912, 38912, 39168, 39168, 39424, 39424, 39680, 39680, 39680, 39936, 39936, 40192, 40192, 40192, 40448, 40448, 40704, 40704, 40704, 40960, 40960, 41216, 41216, 41216, 41472, 41472, 41728, 41728, 41728, 41984, 41984, 42240, 42240, 42240, 42496, 42496, 42752, 42752, 42752, 43008, 43008, 43008, 43264, 43264, 43520, 43520, 43520, 43776, 43776, 43776, 44032, 44032, 44288, 44288, 44288, 44544, 44544, 44544, 44800, 44800, 44800, 45056, 45056, 45312, 45312, 45312, 45568, 45568, 45568, 45824, 45824, 45824, 46080, 46080, 46080, 46336, 46336, 46336, 46592, 46592, 46592, 46848, 46848, 47104, 47104, 47104, 47360, 47360, 47360, 47616, 47616, 47616, 47872, 47872, 47872, 48128, 48128, 48128, 48384, 48384, 48384, 48384, 48640, 48640, 48640, 48896, 48896, 48896, 49152, 49152, 49152, 49408, 49408, 49408, 49664, 49664, 49664, 49920, 49920, 49920, 50176, 50176, 50176, 50176, 50432, 50432, 50432, 50688, 50688, 50688, 50944, 50944, 50944, 51200, 51200, 51200, 51200, 51456, 51456, 51456, 51712, 51712, 51712, 51968, 51968, 51968, 51968, 52224, 52224, 52224, 52480, 52480, 52480, 52480, 52736, 52736, 52736, 52992, 52992, 52992, 53248, 53248, 53248, 53248, 53504, 53504, 53504, 53760, 53760, 53760, 53760, 54016, 54016, 54016, 54272, 54272, 54272, 54272, 54528, 54528, 54528, 54528, 54784, 54784, 54784, 55040, 55040, 55040, 55040, 55296, 55296, 55296, 55296, 55552, 55552, 55552, 55808, 55808, 55808, 55808, 56064, 56064, 56064, 56064, 56320, 56320, 56320, 56576, 56576, 56576, 56576, 56832, 56832, 56832, 56832, 57088, 57088, 57088, 57088, 57344, 57344, 57344, 57344, 57600, 57600, 57600, 57856, 57856, 57856, 57856, 58112, 58112, 58112, 58112, 58368, 58368, 58368, 58368, 58624, 58624, 58624, 58624, 58880, 58880, 58880, 58880, 59136, 59136, 59136, 59136, 59392, 59392, 59392, 59392, 59648, 59648, 59648, 59648, 59904, 59904, 59904, 59904, 60160, 60160, 60160, 60160, 60416, 60416, 60416, 60416, 60672, 60672, 60672, 60672, 60928, 60928, 60928, 60928, 60928, 61184, 61184, 61184, 61184, 61440, 61440, 61440, 61440, 61696, 61696, 61696, 61696, 61952, 61952, 61952, 61952, 62208, 62208, 62208, 62208, 62208, 62464, 62464, 62464, 62464, 62720, 62720, 62720, 62720, 62976, 62976, 62976, 62976, 62976, 63232, 63232, 63232, 63232, 63488, 63488, 63488, 63488, 63744, 63744, 63744, 63744, 63744, 64000, 64000, 64000, 64000, 64256, 64256, 64256, 64256, 64256, 64512, 64512, 64512, 64512, 64768, 64768, 64768, 64768, 64768, 65024, 65024, 65024, 65024, 65280, 65280, 65280, 65280};
const uint8 png_sRGB_delta[512] = {};
} // extern "C"

extern "C" {
void png_write_sig(png_structp) { Log("sig"); }
void png_warning(png_structp, png_const_charp m) { Log(m); }
void png_app_warning(png_structp, png_const_charp m) { Log(m); }
void png_app_error(png_structp, png_const_charp m) { Log(m); }
void png_benign_error(png_structp, png_const_charp m) { Log(m); }
[[noreturn]] void png_error(png_structp, png_const_charp m) {
    throw std::runtime_error(m);
}
int png_image_error(png_image*, png_const_charp m) { Log(m); return 0; }
void png_write_IHDR(png_structp p, uint32 w, uint32 h, int bd, int ct, int,
                    int, int) {
    Log("IHDR");
    p->width = p->usr_width = w;
    p->height = p->num_rows = h;
    p->bit_depth = static_cast<uint8>(bd);
    p->color_type = static_cast<uint8>(ct);
    p->channels = ct == 6 ? 4 : ct == 2 ? 3 : ct == 4 ? 2 : 1;
    p->pixel_depth = p->usr_pixel_depth =
        static_cast<uint8>(bd * p->channels);
    if (!p->row_buf) p->row_buf = static_cast<png_bytep>(std::calloc(1, 8192));
}
void png_write_gAMA_fixed(png_structp, int32) { Log("gAMA"); }
void png_write_sRGB(png_structp, int) { Log("sRGB"); }
void png_write_iCCP(png_structp, png_const_charp, png_const_bytep) { Log("iCCP"); }
void png_write_sBIT(png_structp, png_const_bytep, int) { Log("sBIT"); }
void png_write_cHRM_fixed(png_structp, const uint8*) { Log("cHRM"); }
static int g_handle = 0;
int png_handle_as_unknown(png_structp, png_unknown_chunk*) { return g_handle; }
void png_write_chunk(png_structp, png_unknown_chunk* c, png_const_bytep,
                     std::size_t) {
    Log(std::string("chunk:") + std::string(reinterpret_cast<char*>(c->name), 4));
}
void png_write_PLTE(png_structp, png_voidp, uint32) { Log("PLTE"); }
void png_write_tRNS(png_structp, png_bytep, uint32, png_color_16*, int) { Log("tRNS"); }
void png_write_bKGD(png_structp, png_color_16*, int) { Log("bKGD"); }
void png_write_eXIf(png_structp, png_bytep, uint32) { Log("eXIf"); }
void png_write_hIST(png_structp, uint16*, uint32) { Log("hIST"); }
void png_write_oFFs(png_structp, int32, int32, int) { Log("oFFs"); }
void png_write_pCAL(png_structp, png_const_charp, int32, int32, int, int,
                    png_const_charp*, png_const_charp) { Log("pCAL"); }
void png_write_sCAL_s(png_structp, int, png_const_charp, png_const_charp) { Log("sCAL"); }
void png_write_pHYs(png_structp, uint32, uint32, int) { Log("pHYs"); }
void png_write_tIME(png_structp, png_time*) { Log("tIME"); }
void png_write_sPLT(png_structp, png_voidp) { Log("sPLT"); }
void png_write_iTXt(png_structp, int, png_const_charp, png_const_charp,
                    png_const_charp, png_const_charp) { Log("iTXt"); }
void png_write_zTXt(png_structp, png_const_charp, png_const_charp, int) { Log("zTXt"); }
void png_write_tEXt(png_structp, png_const_charp, png_const_charp, int) { Log("tEXt"); }
void png_write_IEND(png_structp) { Log("IEND"); }
png_structp png_create_png_struct(png_const_charp, png_voidp, png_error_ptr,
                                  png_error_ptr, png_voidp, png_voidp,
                                  png_voidp) {
    Log("create_png_struct");
    return static_cast<png_structp>(std::calloc(1, sizeof(png_struct_def)));
}
static png_rw_ptr g_write_fn = nullptr;
void png_set_write_fn(png_structp p, png_voidp io, png_rw_ptr w,
                      png_flush_ptr) {
    p->io_ptr = io;
    g_write_fn = w;
    Log("set_write_fn");
}
void png_write_start_row(png_structp) { Log("start_row"); }
void png_do_write_interlace(png_row_info*, png_bytep) { Log("interlace"); }
void png_do_write_transformations(png_structp, png_row_info*) { Log("transform"); }
void png_do_check_palette_indexes(png_structp, png_row_info*) { Log("check_palette"); }
void png_write_find_filter(png_structp p, png_row_info*) {
    Log("find_filter");
    p->mode |= 0x4; // IDAT written
    if (g_write_fn) {
        uint8 data[4] = {1, 2, 3, 4};
        g_write_fn(p, data, 4);
    }
}
void png_write_finish_row(png_structp p) { Log("finish_row"); ++p->row_number; }
void png_compress_IDAT(png_structp, png_const_bytep, std::size_t, int) { Log("compress_IDAT"); }
void png_flush(png_structp) { Log("flush"); }
void png_destroy_info_struct(png_structp, png_infop* ip) {
    Log("destroy_info");
    if (ip) { std::free(*ip); *ip = nullptr; }
}
int deflateEnd(void*) { Log("deflateEnd"); return 0; }
void png_free_buffer_list(png_structp, png_voidp*) { Log("free_buffer_list"); }
void png_free(png_structp, png_voidp p) { std::free(p); }
void png_destroy_png_struct(png_structp pp) {
    Log("destroy_png");
    std::free(pp);
}
png_voidp png_malloc(png_structp, std::size_t n) { return std::malloc(n); }
png_voidp png_malloc_warn(png_structp, std::size_t n) { return std::malloc(n); }
void png_set_invert_mono(png_structp) { Log("invert_mono"); }
void png_set_shift(png_structp, const uint8*) { Log("shift"); }
void png_set_packing(png_structp) { Log("packing"); }
void png_set_swap_alpha(png_structp) { Log("swap_alpha"); }
void png_set_filler(png_structp, uint32, int flags) {
    // Batch55: arg 1 = filler after (bit 0x80 set di L19
    // set_filler_common flags==1), arg lain (2) = before.
    Log(flags == 1 ? "filler_after" : "filler_before");
}
void png_set_bgr(png_structp) { Log("bgr"); }
void png_set_swap(png_structp) { Log("swap"); }
void png_set_packswap(png_structp) { Log("packswap"); }
void png_set_invert_alpha(png_structp) { Log("invert_alpha"); }
int png_set_interlace_handling(png_structp p) {
    return p->interlace_type ? 7 : 1;
}
int png_safe_execute(png_image*, int (*fn)(png_voidp), png_voidp arg) {
    try {
        return fn(arg);
    } catch (...) {
        return 0;
    }
}
void png_image_free(png_image* image) {
    Log("image_free");
    if (image->opaque) {
        png_structp p = image->opaque->png_ptr;
        png_infop i = image->opaque->info_ptr;
        std::free(image->opaque);
        image->opaque = nullptr;
        if (p) png_destroy_write_struct(&p, &i);
    }
}
png_infop png_create_info_struct(png_structp) {
    return static_cast<png_infop>(std::calloc(1, sizeof(png_info_def)));
}
void png_set_benign_errors(png_structp, int) { Log("benign"); }
void png_set_IHDR(png_structp p, png_infop i, uint32 w, uint32 h, int bd,
                  int ct, int, int, int) {
    Log("set_IHDR");
    i->width = w; i->height = h;
    i->bit_depth = static_cast<uint8>(bd);
    i->color_type = static_cast<uint8>(ct);
    png_write_IHDR(p, w, h, bd, ct, 0, 0, 0);
    g_log.pop_back(); // keep only set_IHDR
}
void png_set_gAMA_fixed(png_structp, png_infop, int32) { Log("set_gAMA"); }
void png_set_cHRM_fixed(png_structp, png_infop, int32, int32, int32, int32,
                        int32, int32, int32, int32) { Log("set_cHRM"); }
void png_set_PLTE(png_structp, png_infop i, png_voidp pal, int n) {
    Log("set_PLTE");
    i->valid |= 0x8;
    i->palette = pal;
    i->num_palette = static_cast<uint16>(n);
    // Record palette bytes for the colormap test.
    const uint8* b = static_cast<const uint8*>(pal);
    Log("pal:" + std::to_string(b[0]) + "," + std::to_string(b[1]) + "," +
        std::to_string(b[2]) + "," + std::to_string(b[3]));
}
void png_set_tRNS(png_structp, png_infop i, png_bytep t, int n,
                  png_color_16*) {
    Log("set_tRNS:" + std::to_string(n) + ":" + std::to_string(t[0]));
    i->valid |= 0x10;
    i->trans_alpha = t;
    i->num_trans = static_cast<uint16>(n);
}
void png_set_sRGB(png_structp, png_infop i, int) {
    Log("set_sRGB");
    i->valid |= 0x800;
}
std::size_t png_get_rowbytes(png_structp, png_infop) { return 8192; }
void png_safe_error(png_structp, png_const_charp) {}
void png_safe_warning(png_structp, png_const_charp) {}
} // extern "C"

static png_structp MakePng() {
    g_log.clear();
    return png_create_write_struct("1.6.34", nullptr, nullptr, nullptr);
}
static png_infop MakeInfo() {
    return static_cast<png_infop>(std::calloc(1, sizeof(png_info_def)));
}

int main() {
    // create + setters
    png_structp png = MakePng();
    assert(png && png->zbuffer_size == 8192 && png->compression_level == -1);
    assert(png->compression_window_bits == 15 && png->text_compression_level == -1);
    assert(png->text_compression_window_bits == 15 && (png->flags & 0x200000));
    png_set_compression_level(png, 6);
    png_set_compression_mem_level(png, 9);
    png_set_compression_strategy(png, 2);
    assert(png->compression_level == 6 && png->compression_mem_level == 9);
    assert(png->compression_strategy == 2 && (png->flags & 1));
    png_set_compression_window_bits(png, 20);
    assert(png->compression_window_bits == 15);
    png_set_compression_window_bits(png, 5);
    assert(png->compression_window_bits == 8);
    png_set_compression_method(png, 7);
    assert(png->compression_method == 7); // stored anyway
    png_set_text_compression_level(png, 3);
    png_set_text_compression_mem_level(png, 4);
    png_set_text_compression_strategy(png, 1);
    png_set_text_compression_window_bits(png, 12);
    png_set_text_compression_method(png, 8);
    assert(png->text_compression_level == 3 && png->text_compression_mem_level == 4);
    assert(png->text_compression_strategy == 1 &&
           png->text_compression_window_bits == 12);
    png_set_flush(png, -5);
    assert(png->flush_rows == 0);
    png_set_flush(png, 7);
    assert(png->flush_rows == 7);
    png_set_filter_heuristics(png, 0, 0, nullptr, nullptr); // no-op
    png_set_filter_heuristics_fixed(png, 0, 0, nullptr, nullptr);
    png_set_write_status_fn(png, nullptr);
    png_set_write_user_transform_fn(png, nullptr);
    assert(png->transformations & 0x100000);
    png->transformations = 0;
    // null-safety
    png_set_compression_level(nullptr, 1);
    png_write_info(nullptr, nullptr);
    png_write_end(nullptr, nullptr);
    png_write_row(nullptr, nullptr);
    png_destroy_write_struct(nullptr, nullptr);

    // time conversion
    std::tm tm{};
    tm.tm_year = 124; tm.tm_mon = 11; tm.tm_mday = 17;
    tm.tm_hour = 9; tm.tm_min = 34; tm.tm_sec = 18;
    png_time pt{};
    png_convert_from_struct_tm(&pt, &tm);
    assert(pt.year == 2024 && pt.month == 12 && pt.day == 17 && pt.hour == 9);
    png_convert_from_time_t(&pt, 0);
    assert(pt.year == 1970 && pt.month == 1 && pt.day == 1 && pt.hour == 0);

    // write_info / write_end chunk flow
    png_infop info = MakeInfo();
    info->width = 2; info->height = 1; info->bit_depth = 8; info->color_type = 2;
    info->valid = 0x8 | 0x10 | 0x20 | 0x200 | 0x1 | 0x2 | 0x4;
    info->field_7e = 0x18; // gAMA + cHRM gates
    info->num_palette = 1;
    uint8 trans_alpha[2] = {10, 20};
    info->trans_alpha = trans_alpha;
    info->num_trans = 2;
    png_text texts[3] = {};
    texts[0].compression = -1; texts[0].key = "a"; texts[0].text = "x";
    texts[1].compression = 0; texts[1].key = "b"; texts[1].text = "y";
    texts[2].compression = 2; texts[2].key = "c"; texts[2].text = "z";
    info->text = texts; info->num_text = 3;
    png_unknown_chunk unknown[1] = {};
    std::memcpy(unknown[0].name, "abCD", 4);
    unknown[0].location = 1 | 2 | 8;
    info->unknown_chunks = unknown; info->num_unknown_chunks = 1;
    g_handle = 3;
    g_log.clear();
    png_write_info(png, info);
    assert(Logged("sig") && Logged("IHDR") && Logged("gAMA") && Logged("sBIT"));
    assert(Logged("cHRM") && Logged("PLTE") && Logged("tRNS") && Logged("bKGD"));
    assert(Logged("tIME") && Logged("tEXt") && Logged("zTXt") && Logged("iTXt"));
    assert(CountLogged("chunk:abCD") == 2); // where=1 and where=2
    assert(texts[0].compression == -3 && texts[1].compression == -2 &&
           texts[2].compression == -2);
    assert(png->mode & 0x400 && png->mode & 0x200);
    // second write_info_before_PLTE is a no-op
    g_log.clear();
    png_write_info_before_PLTE(png, info);
    assert(g_log.empty());
    // write_end requires IDAT mode bit
    bool threw = false;
    try { png_write_end(png, info); } catch (const std::runtime_error&) { threw = true; }
    assert(threw);
    png->mode |= 0x4;
    g_log.clear();
    png_write_end(png, info);
    assert(Logged("IEND") && CountLogged("chunk:abCD") == 1);
    assert(!Logged("tEXt")); // already-written text skipped
    assert(png->mode & 0x8);

    // paletted without palette errors
    png_structp png2 = MakePng();
    png_infop info2 = MakeInfo();
    info2->width = 1; info2->height = 1; info2->bit_depth = 8;
    info2->color_type = 3;
    threw = false;
    try { png_write_info(png2, info2); } catch (const std::runtime_error&) { threw = true; }
    assert(threw);

    // write_row + rows + image + flush
    png_structp png3 = MakePng();
    png_infop info3 = MakeInfo();
    info3->width = 2; info3->height = 2; info3->bit_depth = 8;
    info3->color_type = 2;
    png_write_info(png3, info3);
    uint8 row[6] = {1, 2, 3, 4, 5, 6};
    g_log.clear();
    png_write_row(png3, row);
    assert(Logged("start_row") && Logged("find_filter"));
    assert(png3->row_buf[1] == 1 && png3->row_buf[6] == 6);
    png_bytep rows[2] = {row, row};
    png_write_rows(png3, rows, 2);
    png_write_image(png3, rows);
    assert(CountLogged("find_filter") == 5);
    png3->row_number = 0; png3->num_rows = 2;
    g_log.clear();
    png_write_flush(png3);
    assert(Logged("compress_IDAT") && Logged("flush"));
    png3->row_number = 2;
    g_log.clear();
    png_write_flush(png3);
    assert(g_log.empty());

    // interlace pass skipping: pass 2 only writes row 4 mod 8
    png3->interlace_type = 1;
    png3->transformations = 0x2;
    png3->pass = 2;
    png3->row_number = 3;
    g_log.clear();
    png_write_row(png3, row);
    assert(Logged("finish_row") && !Logged("find_filter"));
    png3->row_number = 4;
    g_log.clear();
    png_write_row(png3, row);
    assert(Logged("find_filter"));

    // set_filter
    png_structp png4 = MakePng();
    png4->width = 4; png4->height = 4; png4->bit_depth = 8; png4->channels = 3;
    png4->row_buf = static_cast<png_bytep>(std::calloc(1, 64));
    png4->prev_row = static_cast<png_bytep>(std::calloc(1, 64));
    png_set_filter(png4, 0, 0xf8);
    assert(png4->do_filter == 0xf8 && png4->filtered_row && png4->filtered_row2);
    png_set_filter(png4, 0, 2);
    assert(png4->do_filter == 2);
    threw = false;
    try { png_set_filter(png4, 9, 0); } catch (const std::runtime_error&) { threw = true; }
    assert(threw);

    // write_png transforms
    png_structp png5 = MakePng();
    png_infop info5 = MakeInfo();
    info5->width = 1; info5->height = 1; info5->bit_depth = 8;
    info5->color_type = 6; info5->valid = 0x8000 | 0x2;
    png_bytep prow[1] = {row};
    info5->row_pointers = prow;
    g_log.clear();
    png_write_png(png5, info5, 0x20 | 0x40 | 0x4 | 0x100 | 0x800 | 0x80 |
                                   0x200 | 0x8 | 0x400,
                  nullptr);
    assert(Logged("invert_mono") && Logged("shift") && Logged("packing"));
    // transforms 0x800 -> png_set_filler arg 1 = after (batch55)
    assert(Logged("swap_alpha") && Logged("filler_after") && Logged("bgr"));
    assert(Logged("swap") && Logged("packswap") && Logged("invert_alpha"));
    assert(Logged("IEND"));

    // destroy
    png_structp png6 = MakePng();
    png_infop info6 = MakeInfo();
    png6->flags |= 0x2;
    png6->row_buf = static_cast<png_bytep>(std::malloc(8));
    g_log.clear();
    png_destroy_write_struct(&png6, &info6);
    assert(png6 == nullptr && info6 == nullptr && Logged("deflateEnd"));
    assert(Logged("destroy_png"));

    // image_memory_write counting + overflow
    {
        png_structp p = MakePng();
        png_image_write_control ctl{};
        uint8 mem[8] = {};
        ctl.memory = mem; ctl.memory_bytes = 4; ctl.output_bytes = 0;
        p->io_ptr = &ctl;
        uint8 data[6] = {9, 8, 7, 6, 5, 4};
        image_memory_write(p, data, 6); // too big for capacity: counts only
        assert(ctl.output_bytes == 6 && mem[0] == 0);
        ctl.output_bytes = 0; ctl.memory_bytes = 8;
        image_memory_write(p, data, 6);
        assert(ctl.output_bytes == 6 && mem[0] == 9 && mem[5] == 4);
        image_memory_flush(p);
        png_destroy_write_struct(&p, nullptr);
    }

    // png_image_write_to_memory: 2x1 RGB 8-bit, direct rows
    {
        png_image image{};
        image.version = 1; image.width = 2; image.height = 1;
        image.format = 0x02; // colour
        uint8 pixels[6] = {255, 0, 0, 0, 255, 0};
        uint8 out[256] = {};
        std::size_t out_bytes = sizeof(out);
        g_log.clear(); g_write_fn = nullptr;
        int ok = png_image_write_to_memory(&image, out, &out_bytes, 0, pixels,
                                           0, nullptr);
        assert(ok == 1);
        assert(out_bytes == 4); // stub find_filter writes 4 bytes per row
        assert(Logged("set_IHDR") && Logged("set_sRGB") && Logged("IEND"));
        // counting mode
        std::size_t need = 123;
        ok = png_image_write_to_memory(&image, nullptr, &need, 0, pixels, 0,
                                       nullptr);
        assert(ok == 1 && need == 4);
        // bad version / args
        image.version = 2;
        assert(png_image_write_to_memory(&image, out, &out_bytes, 0, pixels,
                                         0, nullptr) == 0);
        image.version = 1;
        assert(png_image_write_to_memory(&image, out, nullptr, 0, pixels, 0,
                                         nullptr) == 0);
        assert(png_image_write_to_memory(nullptr, out, &out_bytes, 0, pixels,
                                         0, nullptr) == 0);
    }

    // colormap image: 2 entries RGBA 8-bit
    {
        png_image image{};
        image.version = 1; image.width = 2; image.height = 1;
        image.format = 0x08 | 0x02 | 0x01;
        image.colormap_entries = 2;
        uint8 cmap[8] = {255, 0, 0, 128, 0, 255, 0, 255};
        uint8 pixels[2] = {0, 1};
        uint8 out[256];
        std::size_t out_bytes = sizeof(out);
        g_log.clear();
        int ok = png_image_write_to_memory(&image, out, &out_bytes, 0, pixels,
                                           0, cmap);
        assert(ok == 1);
        assert(Logged("pal:255,0,0,0"));
        assert(Logged("set_tRNS:1:128"));
        assert(Logged("packing")); // entries <= 16
    }

    // 16-bit linear RGBA, convert to 8-bit (png_write_image_8bit path)
    {
        png_image image{};
        image.version = 1; image.width = 1; image.height = 1;
        image.format = 0x02 | 0x01 | 0x04;
        uint16 pixels[4] = {0xffff, 0, 0, 0xffff};
        uint8 out[256];
        std::size_t out_bytes = sizeof(out);
        g_log.clear();
        int ok = png_image_write_to_memory(&image, out, &out_bytes, 1, pixels,
                                           0, nullptr);
        assert(ok == 1 && Logged("set_sRGB"));
    }
    // 16-bit linear RGBA, keep 16-bit (png_write_image_16bit path)
    {
        png_image image{};
        image.version = 1; image.width = 1; image.height = 1;
        image.format = 0x02 | 0x01 | 0x04;
        uint16 pixels[4] = {0x8000, 0x4000, 0x2000, 0x8000};
        uint8 out[256];
        std::size_t out_bytes = sizeof(out);
        g_log.clear();
        int ok = png_image_write_to_memory(&image, out, &out_bytes, 0, pixels,
                                           0, nullptr);
        assert(ok == 1 && Logged("set_gAMA") && Logged("set_cHRM"));
        assert(Logged("swap"));
    }

    // to_file / to_stdio
    {
        png_image image{};
        image.version = 1; image.width = 1; image.height = 1;
        image.format = 0; // gray
        uint8 pixel = 42;
        const char* path = "/tmp/l16_test.png";
        int ok = png_image_write_to_file(&image, path, 0, &pixel, 0, nullptr);
        assert(ok == 1);
        std::FILE* f = std::fopen(path, "rb");
        assert(f != nullptr);
        std::fclose(f);
        std::remove(path);
        assert(png_image_write_to_file(&image, nullptr, 0, &pixel, 0,
                                       nullptr) == 0);
        assert(png_image_write_to_stdio(&image, nullptr, 0, &pixel, 0,
                                        nullptr) == 0);
    }

    std::cout << "test_lib_l16_libpng: all tests passed\n";
    return 0;
}
