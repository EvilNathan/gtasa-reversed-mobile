// Tes host chunk L17_libpng (pngwutil.c). Stub externals hanya di sini:
// png_write_data menangkap keluaran, CRC32 asli, deflate palsu menyalin
// masukan apa adanya (ret 1 = Z_STREAM_END saat flush Z_FINISH habis).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/library/libpng/L17PngWutil.h"

using namespace gtasa::library::libpng_l17;

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static std::vector<std::uint8_t> g_out;
struct PngError {
    std::string message;
};
static std::vector<std::string> g_warnings;
static int g_flushes = 0;
static int g_deflate_init_window = -999;
static int g_deflate_init_strategy = -999;

extern "C" {
void png_write_data(png_struct*, const std::uint8_t* data,
                    std::size_t length) {
    g_out.insert(g_out.end(), data, data + length);
}
void png_reset_crc(png_struct* p) { p->crc = 0; }
void png_calculate_crc(png_struct* p, const std::uint8_t* data,
                       std::size_t length) {
    std::uint32_t crc = p->crc ^ 0xffffffffu;
    for (std::size_t i = 0; i < length; ++i) {
        crc ^= data[i];
        for (int k = 0; k < 8; ++k)
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    p->crc = crc ^ 0xffffffffu;
}
[[noreturn]] void png_error(png_struct*, const char* msg) {
    throw PngError{msg ? msg : ""};
}
void png_warning(png_struct*, const char* msg) {
    g_warnings.emplace_back(msg);
}
void png_app_warning(png_struct*, const char* msg) {
    g_warnings.emplace_back(msg);
}
void* png_malloc(png_struct*, std::size_t size) {
    return std::malloc(size == 0 ? 1 : size);
}
void* png_malloc_base(png_struct*, std::size_t size) {
    return std::malloc(size == 0 ? 1 : size);
}
void* png_calloc(png_struct*, std::size_t size) {
    return std::calloc(1, size == 0 ? 1 : size);
}
void png_free(png_struct*, void* ptr) { std::free(ptr); }
int png_check_keyword(png_struct*, const char* key, char* buffer) {
    if (key == nullptr || key[0] == 0 || std::strlen(key) > 79) return 0;
    std::strcpy(buffer, key);
    return static_cast<int>(std::strlen(key));
}
std::size_t png_safecat(char* buffer, std::size_t bufsize, std::size_t pos,
                        const char* string) {
    while (*string != 0 && pos + 1 < bufsize) buffer[pos++] = *string++;
    buffer[pos] = 0;
    return pos;
}
void png_save_int_32(std::uint8_t* buf, std::int32_t i) {
    png_save_uint_32(buf, static_cast<std::uint32_t>(i));
}
void png_zstream_error(png_struct* p, int) {
    if (p->zstream.msg == nullptr) p->zstream.msg = "zstream error";
}
void png_write_flush(png_struct*) { ++g_flushes; }
int deflate(z_stream* strm, int flush) {
    std::uint32_t n = strm->avail_in < strm->avail_out
                          ? strm->avail_in
                          : strm->avail_out;
    if (n != 0) std::memcpy(strm->next_out, strm->next_in, n);
    strm->next_in += n;
    strm->next_out += n;
    strm->avail_in -= n;
    strm->avail_out -= n;
    return (flush == 4 && strm->avail_in == 0) ? 1 : 0;
}
int deflateInit2_(z_stream*, int, int, int window_bits, int, int strategy,
                  const char*, int) {
    g_deflate_init_window = window_bits;
    g_deflate_init_strategy = strategy;
    return 0;
}
int deflateReset(z_stream*) { return 0; }
int deflateEnd(z_stream*) { return 0; }
}  // extern "C"

static png_struct* NewPng() {
    auto* p = static_cast<png_struct*>(std::calloc(1, sizeof(png_struct)));
    p->zbuffer_size = 8192;
    p->zlib_level = 6;
    p->zlib_method = 8;
    p->zlib_window_bits = 15;
    p->zlib_mem_level = 8;
    p->zlib_text_level = 9;
    p->zlib_text_method = 8;
    p->zlib_text_window_bits = 15;
    p->zlib_text_mem_level = 8;
    p->zlib_text_strategy = 0;
    return p;
}
static void Reset() {
    g_out.clear();
    g_warnings.clear();
}
static bool OutContains(const char* s) {
    std::string hay(g_out.begin(), g_out.end());
    return hay.find(s) != std::string::npos;
}
static std::uint32_t OutU32(std::size_t at) {
    return (std::uint32_t(g_out[at]) << 24) |
           (std::uint32_t(g_out[at + 1]) << 16) |
           (std::uint32_t(g_out[at + 2]) << 8) | g_out[at + 3];
}

int main() {
    // save_uint + sig + chunk dasar (CRC terverifikasi dari stub asli).
    {
        std::uint8_t buf[4];
        png_save_uint_32(buf, 0xdeadbeefu);
        CHECK(buf[0] == 0xde && buf[3] == 0xef);
        png_save_uint_16(buf, 0x12345678u);
        CHECK(buf[0] == 0x56 && buf[1] == 0x78);
        png_struct* p = NewPng();
        Reset();
        png_write_sig(p);
        CHECK(g_out.size() == 8 && g_out[0] == 137 && g_out[7] == 10);
        CHECK(p->io_state == 0x12 && (p->mode & 0x1000u) != 0);
        Reset();
        const std::uint8_t data[3] = {1, 2, 3};
        png_write_chunk(p, reinterpret_cast<const std::uint8_t*>("abCD"),
                        data, 3);
        CHECK(g_out.size() == 15 && OutU32(0) == 3);
        CHECK(std::memcmp(&g_out[4], "abCD", 4) == 0);
        CHECK(p->chunk_name == 0x61624344u && p->io_state == 0x82);
        png_write_chunk(nullptr,
                        reinterpret_cast<const std::uint8_t*>("abCD"), data,
                        3);
        std::free(p);
    }
    // IHDR valid + tidak valid + do_filter bawaan.
    {
        png_struct* p = NewPng();
        Reset();
        png_write_IHDR(p, 4, 2, 8, 2, 0, 0, 0);
        CHECK(OutContains("IHDR"));
        CHECK(p->channels == 3 && p->pixel_depth == 24 &&
              p->rowbytes == 12 && p->do_filter == 0xf8 && p->mode == 1);
        CHECK(OutU32(8) == 4 && OutU32(12) == 2 && g_out[16] == 8);
        Reset();
        bool threw = false;
        try {
            png_write_IHDR(p, 4, 2, 4, 2, 0, 0, 0);
        } catch (const PngError& e) {
            threw = true;
            CHECK(e.message == "Invalid bit depth for RGB image");
        }
        CHECK(threw);
        Reset();
        p->do_filter = 0;
        png_write_IHDR(p, 4, 2, 8, 3, 1, 5, 9);
        CHECK(p->do_filter == 0x08 && p->interlaced == 1 &&
              p->filter_type == 0 && g_warnings.size() == 3);
        std::free(p);
    }
    // PLTE + image_size (interlace dihitung brute-force Adam7).
    {
        png_struct* p = NewPng();
        png_write_IHDR(p, 16, 16, 8, 3, 0, 0, 1);
        png_color pal[2] = {{255, 0, 0}, {0, 255, 0}};
        Reset();
        png_write_PLTE(p, pal, 2);
        CHECK(OutContains("PLTE") && p->num_palette == 2 &&
              (p->mode & 2u) != 0);
        Reset();
        bool threw = false;
        try {
            png_write_PLTE(p, pal, 300);
        } catch (const PngError& e) {
            threw = true;
            CHECK(e.message == "Invalid number of colors in palette");
        }
        CHECK(threw);
        p->pixel_depth = 8;
        std::size_t expect = 0;
        const int xs[7] = {0, 4, 0, 2, 0, 1, 0};
        const int ys[7] = {0, 0, 4, 0, 2, 0, 1};
        const int xst[7] = {8, 8, 4, 4, 2, 2, 1};
        const int yst[7] = {8, 8, 8, 4, 4, 2, 2};
        for (int i = 0; i < 7; ++i) {
            int iw = (16 - xs[i] + xst[i] - 1) / xst[i];
            int ih = (16 - ys[i] + yst[i] - 1) / yst[i];
            expect += static_cast<std::size_t>(iw + 1) * ih;
        }
        CHECK(png_image_size(p) == expect);
        p->height = 40000;
        CHECK(png_image_size(p) == static_cast<std::size_t>(-1));
        std::free(p);
    }
    // Chunk ancillary sederhana + quirk tIME minute.
    {
        png_struct* p = NewPng();
        p->usr_bit_depth = 8;
        p->bit_depth = 8;
        p->num_palette = 4;
        Reset();
        png_write_gAMA_fixed(p, 45455);
        png_write_sRGB(p, 0);
        png_write_sRGB(p, -1);  // lolos (signed), quirk
        CHECK(g_warnings.empty());
        png_color_8 sb = {8, 7, 6, 5, 4};
        png_write_sBIT(p, &sb, 6);
        png_xy xy = {1, 2, 3, 4, 5, 6, 7, 8};
        std::size_t before = g_out.size();
        png_write_cHRM_fixed(p, &xy);
        CHECK(OutU32(before + 8) == 7);  // whitex dulu
        png_color_16 tc = {};
        tc.red = 1; tc.green = 2; tc.blue = 3; tc.gray = 4;
        png_write_tRNS(p, nullptr, &tc, 0, 2);
        tc.red = 0x100;
        png_write_tRNS(p, nullptr, &tc, 0, 2);
        CHECK(g_warnings.size() == 1);
        png_write_bKGD(p, &tc, 3);  // index 0 < 4
        std::uint8_t exif[3] = {9, 8, 7};
        png_write_eXIf(p, exif, 3);
        std::uint16_t hist[2] = {10, 20};
        png_write_hIST(p, hist, 2);
        png_write_oFFs(p, -5, 6, 1);
        png_write_pHYs(p, 2835, 2835, 1);
        png_time t = {};
        t.year = 2026; t.month = 12; t.day = 17; t.hour = 9;
        t.minute = 200;  // tidak divalidasi, quirk TERAMATI
        t.second = 60;
        png_write_tIME(p, &t);
        CHECK(OutContains("tIME"));
        t.month = 13;
        png_write_tIME(p, &t);
        CHECK(g_warnings.size() == 2);
        png_write_IEND(p);
        CHECK(OutContains("IEND") && (p->mode & 0x10u) != 0);
        std::free(p);
    }
    // Teks: tEXt, zTXt (deflate palsu = salin), iTXt dua mode, sPLT, pCAL,
    // sCAL_s.
    {
        png_struct* p = NewPng();
        Reset();
        png_write_tEXt(p, "Title", "halo");
        CHECK(OutContains("Title") && OutContains("halo"));
        Reset();
        png_write_zTXt(p, "Title", "halo", -1);
        CHECK(OutContains("tEXt"));
        Reset();
        png_write_zTXt(p, "Title", "halo", 0);
        CHECK(OutContains("zTXt"));  // 2 byte pertama diubah FixZlibHeader
        CHECK(p->zowner == 0);
        Reset();
        png_write_iTXt(p, 1, "Title", "id", "Judul", "halo");
        CHECK(OutContains("iTXt") && OutContains("Judul"));
        Reset();
        png_write_iTXt(p, 2, "Title", nullptr, nullptr, "halo");
        CHECK(OutContains("iTXt"));
        Reset();
        bool threw = false;
        try {
            png_write_iTXt(p, 3, "Title", nullptr, nullptr, "halo");
        } catch (const PngError& e) {
            threw = true;
            CHECK(e.message == "iTXt: invalid compression");
        }
        CHECK(threw);
        png_sPLT_entry entries[1] = {{0x1234, 2, 3, 4, 5}};
        png_sPLT_t splt = {};
        splt.name = "pal";
        splt.depth = 16;
        splt.entries = entries;
        splt.nentries = 1;
        Reset();
        png_write_sPLT(p, &splt);
        CHECK(OutContains("sPLT") && g_out[8 + 4] == 16);
        char* params[2] = {const_cast<char*>("1.0"),
                           const_cast<char*>("2.0")};
        Reset();
        png_write_pCAL(p, "cal", 0, 255, 0, 2, "unit", params);
        CHECK(OutContains("pCAL") && OutContains("1.0"));
        Reset();
        png_write_sCAL_s(p, 1, "2.5", "2.5");
        CHECK(OutContains("sCAL"));
        Reset();
        png_write_sCAL_s(p, 1, std::string(64, '1').c_str(), "1");
        CHECK(g_warnings.size() == 1 && g_out.empty());
        std::free(p);
    }
    // iCCP + deflate_claim konflik owner + window mengecil.
    {
        png_struct* p = NewPng();
        std::vector<std::uint8_t> profile(200, 0);
        profile[2] = 0;
        profile[3] = 200;  // proflen 200
        profile[8] = 2;
        Reset();
        png_write_iCCP(p, "icc", profile.data(), 9999);
        CHECK(OutContains("iCCP"));
        Reset();
        bool threw = false;
        try {
            png_write_iCCP(p, "icc", nullptr, 0);
        } catch (const PngError& e) {
            threw = true;
            CHECK(e.message == "No profile for iCCP chunk");
        }
        CHECK(threw);
        // Klaim saat IDAT pemilik: -2 + pesan.
        p->zowner = 0x49444154u;
        Reset();
        CHECK(png_deflate_claim(p, 0x7a545874u, 10) == -2);
        CHECK(std::strcmp(p->zstream.msg, "in use by IDAT") == 0);
        CHECK(g_warnings.size() == 1 &&
              g_warnings[0].find("zTXt: IDAT using zstream") == 0);
        // Window: masukan kecil mengecilkan window_bits 15 -> 10
        // (needed 272 <= 512, berhenti saat window 256 < 272).
        p->zowner = 0;
        p->flags = 0;
        p->do_filter = 0xf8;
        CHECK(png_deflate_claim(p, 0x49444154u, 10) == 0);
        CHECK(g_deflate_init_window == 10);
        CHECK(g_deflate_init_strategy == 1);  // do_filter != NONE
        std::free(p);
    }
    // text_compress meluap ke zbuffer_list + free_buffer_list.
    {
        png_struct* p = NewPng();
        p->zbuffer_size = 16;
        std::vector<std::uint8_t> input(2000, 'a');
        png_compression_state state;
        state.input = input.data();
        state.input_size = input.size();
        state.output_size = 0;
        CHECK(png_text_compress(p, 0x7a545874u, &state, 10) == 0);
        CHECK(state.output_size == 2000);
        CHECK(p->zbuffer_list != nullptr);
        png_free_buffer_list(p, &p->zbuffer_list);
        CHECK(p->zbuffer_list == nullptr);
        std::free(p);
    }
    // compress_IDAT: buffer penuh + akhir, mode/zowner dibersihkan.
    {
        png_struct* p = NewPng();
        p->width = 4; p->height = 1; p->rowbytes = 4;
        p->zbuffer_size = 8;
        std::uint8_t input[20];
        for (int i = 0; i < 20; ++i) input[i] = std::uint8_t(i);
        Reset();
        png_compress_IDAT(p, input, sizeof(input), 4);
        CHECK(OutContains("IDAT"));
        CHECK(p->zowner == 0 && (p->mode & 0xcu) == 0xcu);
        std::free(p->zbuffer_list);
        std::free(p);
    }
    // start_row/finish_row/interlace/find_filter.
    {
        png_struct* p = NewPng();
        p->width = 8; p->height = 8;
        p->usr_bit_depth = 8; p->usr_channels = 1;
        p->pixel_depth = 8; p->do_filter = 0xf8; p->interlaced = 1;
        png_write_start_row(p);
        CHECK(p->row_buf != nullptr && p->try_row != nullptr &&
              p->tst_row != nullptr && p->prev_row != nullptr);
        CHECK(p->num_rows == 1 && p->usr_width == 1);
        // Pass berikutnya yang berisi: 1 (xstart 4 < 8).
        p->row_number = 0;
        png_write_finish_row(p);
        CHECK(p->pass == 1 && p->usr_width == 1);
        std::free(p->row_buf); std::free(p->try_row);
        std::free(p->tst_row); std::free(p->prev_row);
        std::free(p);
    }
    {
        // Interlace 1bpp pass 0: kolom 0 dan 8 dari 16.
        png_row_info ri = {};
        ri.width = 16; ri.pixel_depth = 1; ri.rowbytes = 2;
        std::uint8_t row[2] = {0x80, 0x80};
        png_do_write_interlace(&ri, row, 0);
        CHECK(ri.width == 2 && row[0] == 0xc0);
        // 8bpp pass 1: kolom 4,12.
        ri.width = 16; ri.pixel_depth = 8; ri.rowbytes = 16;
        std::uint8_t row8[16];
        for (int i = 0; i < 16; ++i) row8[i] = std::uint8_t(i);
        png_do_write_interlace(&ri, row8, 1);
        CHECK(ri.width == 2 && row8[0] == 4 && row8[1] == 12);
        // pass 6: tidak berubah.
        ri.width = 16;
        png_do_write_interlace(&ri, row8, 6);
        CHECK(ri.width == 16);
    }
    {
        // find_filter memilih SUB untuk baris menaik konstan.
        png_struct* p = NewPng();
        p->width = 8; p->height = 2; p->rowbytes = 8;
        p->usr_bit_depth = 8; p->usr_channels = 1; p->pixel_depth = 8;
        p->do_filter = 0xf8; p->interlaced = 0;
        p->num_rows = 2; p->flush_dist = 1; p->flush_rows = 0;
        png_write_start_row(p);
        for (int i = 0; i < 8; ++i)
            p->row_buf[1 + i] = std::uint8_t(10 * (i + 1));
        png_row_info ri = {};
        ri.width = 8; ri.rowbytes = 8; ri.pixel_depth = 8;
        Reset();
        g_flushes = 0;
        png_write_find_filter(p, &ri);
        // Data terkompresi (belum di-flush) di zbuffer: filter byte 1
        // (SUB) + selisih 10 semua.
        const std::uint8_t* idat = p->zbuffer_list->output;
        bool found = idat[0] == 1;
        for (int i = 1; i < 9; ++i) found = found && idat[i] == 10;
        CHECK(found);
        CHECK(g_flushes == 1);
        std::free(p->row_buf); std::free(p->try_row);
        std::free(p->tst_row); std::free(p->prev_row);
        if (p->zbuffer_list) std::free(p->zbuffer_list);
        std::free(p);
    }

    if (failures == 0) std::printf("ALL OK\n");
    return failures == 0 ? 0 : 1;
}
