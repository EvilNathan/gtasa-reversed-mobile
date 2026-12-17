// Host tests for L20_libpng (libpng 1.0.12 pngmem/pngpread/pngrio/
// pngwio/pngwtran, reversed, not device-verified).
// Stub eksternal hanya di file ini.

#include "../source/library/libpng/L20PngMisc.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

struct PngError {
    std::string message;
};

// ---- stub eksternal ----
static std::string last_warning;
static std::string last_benign;
static int unknown_handling_result;
static int handle_calls;
static uint32 last_handler_length;
static int inflate_mode; // 0: habiskan input, 1: stream end, -3, 2
static int crc_finish_calls;
static int combine_calls;
static int strip_calls, packswap_calls, swap_calls, bgr_calls, invert_calls;
static int strip_at_start;
static int filter_calls;
static int read_trans_calls;
static int interlace_calls;
static int free_jmpbuf_calls;

extern "C" {
[[noreturn]] void png_error(L20PngStruct*, const char* message) {
    throw PngError{message};
}
void png_warning(L20PngStruct*, const char* m) { last_warning = m; }
void png_benign_error(L20PngStruct*, const char* m) { last_benign = m; }
void png_app_warning(L20PngStruct*, const char* m) { last_warning = m; }
void png_free_jmpbuf(L20PngStruct*) { free_jmpbuf_calls++; }
int png_sig_cmp(unsigned char* sig, std::size_t start,
                std::size_t num_to_check) {
    static const unsigned char kSig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    if (num_to_check > 8)
        return 1;
    for (std::size_t i = 0; i < num_to_check; i++) {
        if (start + i >= 8 || sig[start + i] != kSig[start + i])
            return 1;
    }
    return 0;
}
uint32 png_get_uint_31(L20PngStruct*, unsigned char* buf) {
    return (uint32(buf[0]) << 24) | (uint32(buf[1]) << 16) |
           (uint32(buf[2]) << 8) | buf[3];
}
void png_reset_crc(L20PngStruct*) {}
void png_crc_read(L20PngStruct* png, unsigned char* buf, std::size_t n) {
    png_push_fill_buffer(png, buf, n);
}
void png_calculate_crc(L20PngStruct*, unsigned char*, std::size_t) {}
int png_crc_finish(L20PngStruct* png, uint32) {
    crc_finish_calls++;
    unsigned char buf[4];
    png_push_fill_buffer(png, buf, 4);
    return 0;
}
void png_check_chunk_name(L20PngStruct*, uint32) {}
void png_check_chunk_length(L20PngStruct*, uint32) {}
int png_chunk_unknown_handling(L20PngStruct*, uint32) {
    return unknown_handling_result;
}
void png_handle_unknown(L20PngStruct* png, L20PngInfo*, uint32 length,
                        int) {
    handle_calls++;
    last_handler_length = length;
    // Konsumsi data + CRC seperti handler asli.
    unsigned char tmp[256];
    std::size_t left = length + 4;
    while (left > 0) {
        std::size_t n = left > sizeof(tmp) ? sizeof(tmp) : left;
        png_push_fill_buffer(png, tmp, n);
        left -= n;
    }
}
void png_read_filter_row(L20PngStruct*, L20PngRowInfo*, unsigned char*,
                         unsigned char*, int) {
    filter_calls++;
}
void png_do_read_transformations(L20PngStruct*, L20PngRowInfo*) {
    read_trans_calls++;
}
void png_do_read_interlace(L20PngRowInfo*, unsigned char*, int) {
    interlace_calls++;
}
void png_combine_row(L20PngStruct*, unsigned char*, unsigned char*, int d) {
    combine_calls += d;
}
int inflate(L20ZStream* strm, int) {
    if (inflate_mode == -3)
        return -3;
    if (inflate_mode == 2)
        return 2;
    // Keluarkan satu baris penuh (avail_out -> 0), habiskan input.
    std::memset(strm->next_out, 0xAB, strm->avail_out);
    strm->next_out[0] = 0; // filter none
    strm->next_out += strm->avail_out;
    strm->avail_out = 0;
    strm->avail_in = 0;
    return inflate_mode == 1 ? 1 : 0;
}
void png_do_strip_channel(L20PngRowInfo*, unsigned char*, int at_start) {
    strip_calls++;
    strip_at_start = at_start;
}
void png_do_packswap(L20PngRowInfo*, unsigned char*) { packswap_calls++; }
void png_do_swap(L20PngRowInfo*, unsigned char*) { swap_calls++; }
void png_do_bgr(L20PngRowInfo*, unsigned char*) { bgr_calls++; }
void png_do_invert(L20PngRowInfo*, unsigned char*) { invert_calls++; }
#define STUB_HANDLER(name)                                                 \
    void name(L20PngStruct* png, L20PngInfo*, uint32 length) {             \
        handle_calls++;                                                    \
        last_handler_length = length;                                      \
        unsigned char tmp[256];                                            \
        std::size_t left = length + 4;                                     \
        while (left > 0) {                                                 \
            std::size_t n = left > sizeof(tmp) ? sizeof(tmp) : left;       \
            png_push_fill_buffer(png, tmp, n);                             \
            left -= n;                                                     \
        }                                                                  \
        if (std::strcmp(#name, "png_handle_IHDR") == 0)                    \
            png->mode |= 0x01;                                             \
    }
STUB_HANDLER(png_handle_IHDR)
STUB_HANDLER(png_handle_IEND)
STUB_HANDLER(png_handle_PLTE)
STUB_HANDLER(png_handle_gAMA)
STUB_HANDLER(png_handle_cHRM)
STUB_HANDLER(png_handle_sBIT)
STUB_HANDLER(png_handle_sRGB)
STUB_HANDLER(png_handle_iCCP)
STUB_HANDLER(png_handle_tEXt)
STUB_HANDLER(png_handle_pHYs)
STUB_HANDLER(png_handle_oFFs)
STUB_HANDLER(png_handle_pCAL)
STUB_HANDLER(png_handle_zTXt)
STUB_HANDLER(png_handle_hIST)
STUB_HANDLER(png_handle_sCAL)
STUB_HANDLER(png_handle_sPLT)
STUB_HANDLER(png_handle_tIME)
STUB_HANDLER(png_handle_tRNS)
STUB_HANDLER(png_handle_bKGD)
STUB_HANDLER(png_handle_iTXt)
#undef STUB_HANDLER
} // extern "C"

static L20PngStruct* NewPng() {
    auto* p = static_cast<L20PngStruct*>(std::calloc(1, sizeof(L20PngStruct)));
    return p;
}

static int info_fn_calls, row_fn_calls, end_fn_calls;
static unsigned char* last_row;
static int last_row_pass;
static void OnInfo(L20PngStruct*, L20PngInfo*) { info_fn_calls++; }
static void OnRow(L20PngStruct*, unsigned char* row, uint32, int pass) {
    row_fn_calls++;
    last_row = row;
    last_row_pass = pass;
}
static void OnEnd(L20PngStruct*, L20PngInfo*) { end_fn_calls++; }

int main() {
    // ---- pngmem ----
    L20PngStruct* png = NewPng();
    CHECK(png_malloc(nullptr, 10) == nullptr);
    CHECK(png_calloc(nullptr, 10) == nullptr);
    CHECK(png_malloc_warn(nullptr, 10) == nullptr);
    CHECK(png_malloc_default(nullptr, 10) == nullptr);
    CHECK(png_get_mem_ptr(nullptr) == nullptr);
    void* mem = png_malloc(png, 32);
    CHECK(mem != nullptr);
    png_free(png, mem);
    png_free(png, nullptr);
    png_free(nullptr, mem);
    unsigned char* zeroed =
        static_cast<unsigned char*>(png_calloc(png, 16));
    CHECK(zeroed != nullptr && zeroed[0] == 0 && zeroed[15] == 0);
    png_free_default(png, zeroed);
    bool threw = false;
    try {
        png_malloc(png, 0);
    } catch (const PngError& e) {
        threw = e.message == "Out of memory";
    }
    CHECK(threw);
    threw = false;
    try {
        png_malloc_default(png, 0);
    } catch (const PngError& e) {
        threw = e.message == "Out of Memory";
    }
    CHECK(threw);
    CHECK(png_malloc_warn(png, 0) == nullptr);
    CHECK(last_warning == "Out of memory");
    CHECK(png_malloc_base(png, 0) == nullptr);
    void* base = png_malloc_base(nullptr, 8);
    CHECK(base != nullptr);
    std::free(base);
    // array
    int* arr = static_cast<int*>(png_malloc_array(png, 4, sizeof(int)));
    CHECK(arr != nullptr);
    arr[0] = 11;
    arr[3] = 44;
    int* arr2 = static_cast<int*>(
        png_realloc_array(png, arr, 4, 2, sizeof(int)));
    CHECK(arr2 != nullptr && arr2[0] == 11 && arr2[3] == 44 &&
          arr2[4] == 0 && arr2[5] == 0);
    std::free(arr); // realloc_array tidak membebaskan old (quirk)
    std::free(arr2);
    threw = false;
    try {
        png_malloc_array(png, 0, 4);
    } catch (const PngError& e) {
        threw = e.message == "internal error: array alloc";
    }
    CHECK(threw);
    threw = false;
    try {
        png_realloc_array(png, nullptr, 1, 1, 4);
    } catch (const PngError& e) {
        threw = e.message == "internal error: array realloc";
    }
    CHECK(threw);
    CHECK(png_malloc_array(png, 0x7fffffff, 8) == nullptr);
    // mem fn kustom
    static int custom_malloc_calls;
    auto custom_malloc = [](L20PngStruct*, std::size_t n) -> void* {
        custom_malloc_calls++;
        return std::malloc(n);
    };
    int sentinel = 0;
    png_set_mem_fn(png, &sentinel, custom_malloc, nullptr);
    CHECK(png_get_mem_ptr(png) == &sentinel);
    void* cm = png_malloc(png, 4);
    CHECK(custom_malloc_calls == 1);
    png_free(png, cm); // free_fn null -> free()
    png_set_mem_fn(nullptr, nullptr, nullptr, nullptr);
    // destroy: struct dinolkan, free_fn salinan dipanggil
    static void* destroy_freed;
    static L20PngStruct* destroy_arg;
    auto custom_free = [](L20PngStruct* p, void* ptr) {
        destroy_arg = p;
        destroy_freed = ptr;
        std::free(ptr);
    };
    L20PngStruct* doomed = NewPng();
    png_set_mem_fn(doomed, nullptr, nullptr, custom_free);
    free_jmpbuf_calls = 0;
    png_destroy_png_struct(doomed);
    CHECK(destroy_freed == doomed);
    CHECK(destroy_arg != doomed); // alamat salinan stack
    CHECK(free_jmpbuf_calls == 1);
    png_destroy_png_struct(nullptr);
    std::free(png);

    // ---- io ----
    png = NewPng();
    std::FILE* tmp = std::tmpfile();
    CHECK(tmp != nullptr);
    png_set_write_fn(png, tmp, nullptr, nullptr);
    CHECK(png->write_data_fn == png_default_write_data);
    CHECK(png->output_flush_fn == png_default_flush);
    unsigned char data[4] = {1, 2, 3, 4};
    png_write_data(png, data, 4);
    png_flush(png);
    std::rewind(tmp);
    png_set_read_fn(png, tmp, nullptr);
    CHECK(png->read_data_fn == png_default_read_data);
    CHECK(png->write_data_fn == nullptr);
    CHECK(png->output_flush_fn == nullptr);
    CHECK(last_warning.find("Can't set both") == 0);
    unsigned char back[4] = {};
    png_read_data(png, back, 4);
    CHECK(std::memcmp(data, back, 4) == 0);
    threw = false;
    try {
        png_default_read_data(png, back, 100);
    } catch (const PngError& e) {
        threw = e.message == "Read Error";
    }
    CHECK(threw);
    png->read_data_fn = nullptr;
    threw = false;
    try {
        png_read_data(png, back, 1);
    } catch (const PngError& e) {
        threw = e.message == "Call to NULL read function";
    }
    CHECK(threw);
    threw = false;
    try {
        png_write_data(png, back, 1);
    } catch (const PngError& e) {
        threw = e.message == "Call to NULL write function";
    }
    CHECK(threw);
    png_default_flush(nullptr);
    png_default_read_data(nullptr, back, 1);
    png_default_write_data(nullptr, back, 1);
    std::fclose(tmp);
    std::free(png);

    // ---- progressive read: sig + IHDR + gAMA + IDAT + IEND ----
    png = NewPng();
    L20PngInfo info{};
    png->width = 2;
    png->height = 1;
    png->num_rows = 1;
    png->iwidth = 2;
    png->pixel_depth = 8;
    png->bit_depth = 8;
    png->channels = 1;
    png->color_type = 0;
    png->max_pixel_depth = 8;
    png->rowbytes = 2;
    unsigned char row_buf[16] = {};
    unsigned char prev_row[16] = {};
    png->row_buf = row_buf;
    png->prev_row = prev_row;
    info_fn_calls = row_fn_calls = end_fn_calls = 0;
    png_set_progressive_read_fn(png, &sentinel, OnInfo, OnRow, OnEnd);
    CHECK(png_get_progressive_ptr(png) == &sentinel);
    CHECK(png->read_data_fn == png_push_fill_buffer);
    // png_push_fill_buffer sebagai read fn: salin dari buffer proses
    unsigned char stream[] = {
        137, 80, 78, 71, 13, 10, 26, 10,          // sig
        0, 0, 0, 13, 'I', 'H', 'D', 'R',           // IHDR len 13
        0, 0, 0, 2, 0, 0, 0, 1, 8, 0, 0, 0, 0,   // data
        0, 0, 0, 0,                               // crc
        0, 0, 0, 4, 'g', 'A', 'M', 'A', 0, 0, 0, 1, 0, 0, 0, 0,
        0, 0, 0, 3, 'I', 'D', 'A', 'T', 1, 2, 3, 0, 0, 0, 0,
        0, 0, 0, 0, 'I', 'E', 'N', 'D', 0, 0, 0, 0,
    };
    inflate_mode = 1;
    handle_calls = 0;
    crc_finish_calls = 0;
    // Umpan per potongan kecil untuk melatih save_buffer.
    std::size_t off = 0;
    while (off < sizeof(stream)) {
        std::size_t n = sizeof(stream) - off > 5 ? 5 : sizeof(stream) - off;
        png_process_data(png, &info, stream + off, n);
        off += n;
    }
    CHECK(info_fn_calls == 1);
    CHECK(row_fn_calls == 1);
    CHECK(end_fn_calls == 1);
    CHECK(png->process_mode == 6);
    CHECK(crc_finish_calls == 1);
    CHECK((png->flags & 0x08) != 0);
    std::free(png->save_buffer);
    std::free(png);

    // sig rusak
    png = NewPng();
    unsigned char bad_sig[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    threw = false;
    try {
        png_process_data(png, &info, bad_sig, 8);
    } catch (const PngError& e) {
        threw = e.message == "Not a PNG file" ||
                e.message == "PNG file corrupted by ASCII conversion";
    }
    CHECK(threw);
    std::free(png);

    // pause / skip / restore / some_data
    png = NewPng();
    unsigned char buf[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    png_push_restore_buffer(png, buf, 10);
    CHECK(png->buffer_size == 10 && png->current_buffer_size == 10);
    CHECK(png_process_data_pause(png, 0) == 10);
    CHECK(png->buffer_size == 0);
    png_push_restore_buffer(png, buf, 10);
    CHECK(png_process_data_pause(png, 1) == 0);
    CHECK(png->save_buffer_size == 10);
    CHECK(png_process_data_skip(png) == 0);
    CHECK(last_warning.find("not implemented") != std::string::npos);
    png->process_mode = 99;
    png->buffer_size = 5;
    png_process_some_data(png, &info);
    CHECK(png->buffer_size == 0);
    png_process_some_data(nullptr, &info);
    CHECK(png_process_data_pause(nullptr, 1) == 0);
    // fill_buffer dari save + current
    unsigned char out[10] = {};
    png_push_restore_buffer(png, buf, 4);
    png_push_fill_buffer(png, out, 10);
    CHECK(std::memcmp(out, buf, 10) == 0);
    png_push_fill_buffer(nullptr, out, 1);
    std::free(png->save_buffer);
    std::free(png);

    // have_info/end/row tanpa fn
    png = NewPng();
    png_push_have_info(png, &info);
    png_push_have_end(png, &info);
    png_push_have_row(png, buf);
    png->row_fn = OnRow;
    row_fn_calls = 0;
    png->row_number = 3;
    png->pass = 2;
    png_push_have_row(png, buf);
    CHECK(row_fn_calls == 1 && last_row == buf && last_row_pass == 2);
    combine_calls = 0;
    png_progressive_combine_row(png, buf, buf);
    CHECK(combine_calls == 1);
    png_progressive_combine_row(png, buf, nullptr);
    CHECK(combine_calls == 1);
    std::free(png);

    // process_IDAT_data error paths
    png = NewPng();
    png->row_buf = row_buf;
    png->width = 2;
    png->pixel_depth = 8;
    png->num_rows = 1;
    threw = false;
    try {
        png_process_IDAT_data(png, nullptr, 3);
    } catch (const PngError& e) {
        threw = e.message == "No IDAT data (internal error)";
    }
    CHECK(threw);
    inflate_mode = -3;
    png_process_IDAT_data(png, buf, 3); // benign, tidak throw
    CHECK(last_benign == "IDAT: ADLER32 checksum mismatch");
    CHECK((png->flags & 0x08) != 0);
    png_process_IDAT_data(png, buf, 3); // extra compression warning
    CHECK(last_warning == "Extra compression data in IDAT");
    std::free(png);

    // finish_row interlace: pass maju 0->1 (width besar)
    png = NewPng();
    png->interlaced = 1;
    png->width = 16;
    png->height = 16;
    png->num_rows = 2;
    png->row_number = 1;
    png->rowbytes = 16;
    png->prev_row = prev_row;
    png->pass = 0;
    png_read_push_finish_row(png);
    CHECK(png->pass == 1);
    CHECK(png->iwidth == 2);   // (16+8-1-4)/8
    CHECK(png->num_rows == 2); // (16+8-1-0)/8
    CHECK(png->row_number == 0);
    std::free(png);

    // push_process_row non-interlace + filter error
    png = NewPng();
    png->iwidth = 2;
    png->pixel_depth = 8;
    png->bit_depth = 8;
    png->channels = 1;
    png->max_pixel_depth = 8;
    png->num_rows = 5;
    png->row_buf = row_buf;
    png->prev_row = prev_row;
    png->row_fn = OnRow;
    row_buf[0] = 9;
    threw = false;
    try {
        png_push_process_row(png);
    } catch (const PngError& e) {
        threw = e.message == "bad adaptive filter value";
    }
    CHECK(threw);
    row_buf[0] = 1;
    filter_calls = 0;
    row_fn_calls = 0;
    png_push_process_row(png);
    CHECK(filter_calls == 1);
    CHECK(row_fn_calls == 1);
    CHECK(png->transformed_pixel_depth == 8);
    std::free(png);

    // ---- write transformations ----
    png = NewPng();
    png->row_buf = row_buf;
    L20PngRowInfo ri{};
    // pack 8->1
    png->bit_depth = 1;
    png->transformations = 0x04;
    ri.width = 10;
    ri.rowbytes = 10;
    ri.bit_depth = 8;
    ri.channels = 1;
    ri.pixel_depth = 8;
    unsigned char pack_in[10] = {1, 0, 1, 1, 0, 0, 0, 1, 1, 0};
    std::memcpy(row_buf + 1, pack_in, 10);
    png_do_write_transformations(png, &ri);
    CHECK(row_buf[1] == 0xB1);
    CHECK(row_buf[2] == 0x80);
    CHECK(ri.bit_depth == 1 && ri.rowbytes == 2);
    // shift 8-bit gray sig 5 dari 8: nilai digeser + replikasi
    png->transformations = 0x08;
    png->sig_bit_gray = 5;
    ri.width = 1;
    ri.rowbytes = 1;
    ri.bit_depth = 8;
    ri.channels = 1;
    ri.color_type = 0;
    row_buf[1] = 0x1F; // 11111 -> 11111000 | 111 = 0xFF? unshift=3
    png_do_write_transformations(png, &ri);
    CHECK(row_buf[1] == 0xFF);
    // swap alpha RGBA rotasi + invert alpha
    png->transformations = 0x20000 | 0x80000;
    ri.width = 1;
    ri.bit_depth = 8;
    ri.channels = 4;
    ri.color_type = 6;
    row_buf[1] = 10;
    row_buf[2] = 20;
    row_buf[3] = 30;
    row_buf[4] = 40;
    png_do_write_transformations(png, &ri);
    CHECK(row_buf[1] == 20 && row_buf[2] == 30 && row_buf[3] == 40 &&
          row_buf[4] == static_cast<unsigned char>(~10));
    // strip/packswap/swap/bgr/invert/user diteruskan
    static int user_calls;
    png->write_user_transform_fn =
        [](L20PngStruct*, L20PngRowInfo*, unsigned char*) { user_calls++; };
    png->transformations = 0x100000 | 0x8000 | 0x10000 | 0x10 | 0x01 | 0x20;
    png->flags = 0;
    strip_calls = packswap_calls = swap_calls = bgr_calls = invert_calls = 0;
    png_do_write_transformations(png, &ri);
    CHECK(user_calls == 1 && strip_calls == 1 && packswap_calls == 1 &&
          swap_calls == 1 && bgr_calls == 1 && invert_calls == 1);
    CHECK(strip_at_start == 1);
    png->flags = 0x80;
    png_do_write_transformations(png, &ri);
    CHECK(strip_at_start == 0);
    png_do_write_transformations(nullptr, &ri);
    std::free(png);

    if (failures == 0)
        std::printf("ALL OK\n");
    return failures == 0 ? 0 : 1;
}
