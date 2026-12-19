// L17PngWutil.cpp -- implementasi 37 fungsi pngwutil.c chunk L17_libpng.
// Logika + quirk dari disassembly libGTASA.so (lihat header untuk hash/label).
// Banyak fungsi di binary meng-inline png_write_chunk_start/data/end;
// di sini pemanggilan fungsi yang sama dipakai (perilaku io_state/crc identik,
// TERAMATI dari urutan store io_state 0x22 -> 0x42 -> 0x82).
#include "L17PngWutil.h"

#include <cstring>

using namespace gtasa::library::libpng_l17;

// Callee eksternal (alamat asli di libGTASA.so, dari relokasi PLT).
extern "C" {
void png_write_data(png_struct* png_ptr, const std::uint8_t* data,
                    std::size_t length);                 // 0x2A5930
void png_reset_crc(png_struct* png_ptr);                 // 0x28B7EC
void png_calculate_crc(png_struct* png_ptr,
                       const std::uint8_t* data,
                       std::size_t length);              // 0x28B81C
// TERAMATI: png_error never returns (longjmp; definition L18PngRead.cpp).
[[noreturn]] void png_error(png_struct* png_ptr, const char* msg);  // 0x290434
void png_warning(png_struct* png_ptr, const char* msg);  // 0x290610
void png_app_warning(png_struct* png_ptr,
                     const char* msg);                   // 0x290E88
void* png_malloc(png_struct* png_ptr, std::size_t size); // 0x2927B0
void* png_malloc_base(png_struct* png_ptr,
                      std::size_t size);                 // 0x292804
void* png_calloc(png_struct* png_ptr, std::size_t size); // 0x292728
void png_free(png_struct* png_ptr, void* ptr);           // 0x292708
int png_check_keyword(png_struct* png_ptr, const char* key,
                      char* buffer);                     // 0x2A4D04
std::size_t png_safecat(char* buffer, std::size_t bufsize,
                        std::size_t pos,
                        const char* string);             // 0x2904A4
void png_save_int_32(std::uint8_t* buf, std::int32_t i); // 0x28C0E4
void png_zstream_error(png_struct* png_ptr, int ret);    // 0x28C54C
void png_write_flush(png_struct* png_ptr);               // 0x2A665C
int deflate(z_stream* strm, int flush);                  // 0x2AE86C
int deflateInit2_(z_stream* strm, int level, int method, int window_bits,
                  int mem_level, int strategy, const char* version,
                  int stream_size);                      // 0x2AE1EC
int deflateReset(z_stream* strm);                        // 0x2AE568
int deflateEnd(z_stream* strm);                          // 0x2AE4A4
}

namespace {

// Nama chunk sebagai u32 big-endian (TERAMATI: 'IDAT' == 0x49444154).
constexpr std::uint32_t ChunkName(const char (&s)[5]) {
    return (std::uint32_t(std::uint8_t(s[0])) << 24) |
           (std::uint32_t(std::uint8_t(s[1])) << 16) |
           (std::uint32_t(std::uint8_t(s[2])) << 8) |
           std::uint32_t(std::uint8_t(s[3]));
}
constexpr std::uint32_t kIdat = ChunkName("IDAT");

// Tulis satu chunk utuh lewat start/data/end (padanan inline di binary).
void WriteChunk(png_struct* png_ptr, const char (&name)[5],
                const std::uint8_t* data, std::size_t length) {
    png_write_chunk_start(
        png_ptr, reinterpret_cast<const std::uint8_t*>(name),
        static_cast<std::uint32_t>(length));
    png_write_chunk_data(png_ptr, data, length);
    png_write_chunk_end(png_ptr);
}

// Perbaikan header zlib 2 byte di awal buffer terkompresi (TERAMATI, muncul
// ter-inline di png_compress_IDAT 2x dan png_text_compress 1x): turunkan
// CINFO bila ukuran masukan kecil. Quirk TERAMATI: loop berhenti sesudah
// window digeser di bawah ukuran masukan, jadi window akhir bisa setengah
// ukuran masukan (mis. masukan 1000 -> CINFO 2, window 512).
void FixZlibHeader(std::uint8_t* buffer, std::size_t input_size) {
    if (input_size > 16384) return;
    const std::uint8_t cmf = buffer[0];
    if ((cmf & 0x0f) != 8 || (cmf & 0xf0) > 0x70) return;
    const std::uint32_t cinfo = cmf >> 4;
    std::uint32_t window = 0x80u << cinfo;
    if (input_size > window) return;
    std::uint32_t w9 = 0x800u | (cinfo << 12);
    int w10 = (cmf & 0xf0) + 8;
    int w11 = 1 - static_cast<int>(cinfo);
    for (;;) {
        w9 -= 0x1000u;
        w10 -= 0x10;
        if (w11 == 0) break;
        window >>= 1;
        ++w11;
        if (input_size <= window) continue;
        break;
    }
    buffer[0] = static_cast<std::uint8_t>(w10);
    const std::uint32_t hi = buffer[1] & 0xe0u;
    w9 = (w9 | hi) % 31u;
    buffer[1] = static_cast<std::uint8_t>((w9 | hi) ^ 0x1fu);
}

// Tulis data terkompresi png_text_compress: buffer pertama inline 1024 byte
// di state, sisanya rantai zbuffer_list sebesar zbuffer_size (TERAMATI di
// png_write_iCCP/zTXt/iTXt). png_ptr NULL: penulisan dilewati tetapi
// penelusuran buffer + error sisa tetap jalan, seperti aslinya.
void WriteCompressedBuffers(png_struct* png_ptr,
                            const png_compression_state& state) {
    std::uint32_t remaining = state.output_size;
    const std::uint8_t* data = state.output;
    std::uint32_t limit = 1024;
    // shortcut: png_ptr NULL tidak menelusuri zbuffer_list (asli membaca
    // png_ptr+0x1e8 apa adanya dan akan crash), upgrade bila ada pemanggil
    // NULL yang sah.
    png_compression_buffer* next =
        png_ptr != nullptr ? png_ptr->zbuffer_list : nullptr;
    for (;;) {
        const std::uint32_t chunk = remaining < limit ? remaining : limit;
        if (png_ptr != nullptr && chunk != 0)
            png_write_chunk_data(png_ptr, data, chunk);
        remaining -= chunk;
        if (next == nullptr || remaining == 0) break;
        data = next->output;
        limit = png_ptr->zbuffer_size;
        next = next->next;
    }
    if (remaining != 0)
        png_error(png_ptr,
                  "error writing ancillary chunked compressed data");
}

// Tabel Adam7 (TERAMATI di .rodata 0x718354..0x71836f).
constexpr std::uint8_t kXStart[7] = {0, 4, 0, 2, 0, 1, 0};
constexpr std::uint8_t kYStart[7] = {0, 0, 4, 0, 2, 0, 1};
constexpr std::uint8_t kXStep[7] = {8, 8, 4, 4, 2, 2, 1};
constexpr std::uint8_t kYStep[7] = {8, 8, 8, 4, 4, 2, 2};

std::size_t RowBytesFor(std::uint32_t width, std::uint32_t pixel_depth) {
    if (pixel_depth >= 8)
        return static_cast<std::size_t>(width) * (pixel_depth / 8);
    return (static_cast<std::size_t>(width) * pixel_depth + 7) / 8;
}

}  // namespace

extern "C" {

void png_save_uint_32(std::uint8_t* buf, std::uint32_t i) {
    buf[0] = static_cast<std::uint8_t>(i >> 24);
    buf[1] = static_cast<std::uint8_t>(i >> 16);
    buf[2] = static_cast<std::uint8_t>(i >> 8);
    buf[3] = static_cast<std::uint8_t>(i);
}

void png_save_uint_16(std::uint8_t* buf, std::uint32_t i) {
    buf[0] = static_cast<std::uint8_t>(i >> 8);
    buf[1] = static_cast<std::uint8_t>(i);
}

void png_write_sig(png_struct* png_ptr) {
    static constexpr std::uint8_t kSignature[8] = {137, 80, 78, 71,
                                                   13,  10, 26, 10};
    const std::uint8_t sig_bytes = png_ptr->sig_bytes;
    png_ptr->io_state = 0x12;  // PNG_IO_SIGNATURE|PNG_IO_WRITING (INFERENSI nama)
    png_write_data(png_ptr, kSignature + sig_bytes, 8u - sig_bytes);
    if (png_ptr->sig_bytes <= 2) png_ptr->mode |= 0x1000u;
}

void png_write_chunk_start(png_struct* png_ptr,
                           const std::uint8_t* chunk_name,
                           std::uint32_t length) {
    if (png_ptr == nullptr) return;
    std::uint8_t buf[8];
    png_save_uint_32(buf, length);
    std::memcpy(buf + 4, chunk_name, 4);
    png_ptr->io_state = 0x22;  // chunk header|writing
    png_write_data(png_ptr, buf, 8);
    png_ptr->chunk_name = (std::uint32_t(chunk_name[0]) << 24) |
                          (std::uint32_t(chunk_name[1]) << 16) |
                          (std::uint32_t(chunk_name[2]) << 8) |
                          std::uint32_t(chunk_name[3]);
    png_reset_crc(png_ptr);
    png_calculate_crc(png_ptr, buf + 4, 4);
    png_ptr->io_state = 0x42;  // chunk data|writing
}

void png_write_chunk_data(png_struct* png_ptr, const std::uint8_t* data,
                          std::size_t length) {
    if (png_ptr == nullptr || data == nullptr || length == 0) return;
    png_write_data(png_ptr, data, length);
    png_calculate_crc(png_ptr, data, length);
}

void png_write_chunk_end(png_struct* png_ptr) {
    if (png_ptr == nullptr) return;
    std::uint8_t buf[4];
    png_save_uint_32(buf, png_ptr->crc);
    png_ptr->io_state = 0x82;  // chunk crc|writing
    png_write_data(png_ptr, buf, 4);
}

void png_write_chunk(png_struct* png_ptr, const std::uint8_t* chunk_name,
                     const std::uint8_t* data, std::size_t size) {
    if (png_ptr == nullptr) return;
    if ((size >> 31) != 0) {
        png_error(png_ptr, "length exceeds PNG maximum");
        return;  // asli: png_error tidak kembali (longjmp)
    }
    png_write_chunk_start(png_ptr, chunk_name,
                          static_cast<std::uint32_t>(size));
    png_write_chunk_data(png_ptr, data, size);
    png_write_chunk_end(png_ptr);
}

void png_free_buffer_list(png_struct* png_ptr,
                          png_compression_buffer** list) {
    png_compression_buffer* buffer = *list;
    if (buffer == nullptr) return;
    *list = nullptr;
    while (buffer != nullptr) {
        png_compression_buffer* next = buffer->next;
        png_free(png_ptr, buffer);
        buffer = next;
    }
}

void png_write_IHDR(png_struct* png_ptr, std::uint32_t width,
                    std::uint32_t height, int bit_depth, int color_type,
                    int compression_type, int filter_type,
                    int interlace_type) {
    int channels;
    switch (color_type) {
        case 0:  // grayscale
            channels = 1;
            if (bit_depth > 16 ||
                ((1u << bit_depth) & 0x10116u) == 0) {
                png_error(png_ptr,
                          "Invalid bit depth for grayscale image");
                return;
            }
            break;
        case 2:  // RGB
            channels = 3;
            if (bit_depth != 8 && bit_depth != 16) {
                png_error(png_ptr, "Invalid bit depth for RGB image");
                return;
            }
            break;
        case 3:  // palette
            channels = 1;
            // Mask TERAMATI 0x8b untuk bit_depth 1,2,4,8.
            if (static_cast<unsigned>(bit_depth - 1) >= 8 ||
                ((0x8bu >> (bit_depth - 1)) & 1u) == 0) {
                png_error(png_ptr,
                          "Invalid bit depth for paletted image");
                return;
            }
            break;
        case 4:  // grayscale+alpha
            channels = 2;
            if (bit_depth != 8 && bit_depth != 16) {
                png_error(png_ptr,
                          "Invalid bit depth for grayscale+alpha image");
                return;
            }
            break;
        case 6:  // RGBA
            channels = 4;
            if (bit_depth != 8 && bit_depth != 16) {
                png_error(png_ptr, "Invalid bit depth for RGBA image");
                return;
            }
            break;
        default:
            png_error(png_ptr, "Invalid image color type specified");
            return;
    }
    png_ptr->channels = static_cast<std::uint8_t>(channels);
    if (compression_type != 0)
        png_warning(png_ptr, "Invalid compression type specified");
    // Filter 0x40 (intrapixel) hanya sah untuk RGBA bila fitur MNG diizinkan
    // dan mode bit 0x1000 belum terpasang (bit TERAMATI, nama INFERENSI).
    if ((png_ptr->mng_features_permitted & 0x4u) != 0 &&
        (png_ptr->mode & 0x1000u) == 0) {
        if (filter_type != 0 &&
            ((color_type | 4) != 6 || filter_type != 0x40)) {
            png_warning(png_ptr, "Invalid filter type specified");
            filter_type = 0;
        }
    } else if (filter_type != 0) {
        png_warning(png_ptr, "Invalid filter type specified");
        filter_type = 0;
    }
    if (static_cast<unsigned>(interlace_type) >= 2) {
        png_warning(png_ptr, "Invalid interlace type specified");
        interlace_type = 1;
    }
    const std::uint32_t pixel_depth =
        static_cast<std::uint32_t>(channels * bit_depth);
    png_ptr->bit_depth = static_cast<std::uint8_t>(bit_depth);
    png_ptr->color_type = static_cast<std::uint8_t>(color_type);
    png_ptr->pixel_depth = static_cast<std::uint8_t>(pixel_depth);
    png_ptr->interlaced = static_cast<std::uint8_t>(interlace_type);
    png_ptr->filter_type = static_cast<std::uint8_t>(filter_type);
    png_ptr->compression_type = 0;
    png_ptr->width = width;
    png_ptr->height = height;
    png_ptr->rowbytes = RowBytesFor(width, pixel_depth);
    png_ptr->usr_channels = static_cast<std::uint8_t>(channels);
    png_ptr->usr_width = width;
    png_ptr->usr_bit_depth = static_cast<std::uint8_t>(bit_depth);

    std::uint8_t buf[13];
    png_save_uint_32(buf, width);
    png_save_uint_32(buf + 4, height);
    buf[8] = static_cast<std::uint8_t>(bit_depth);
    buf[9] = static_cast<std::uint8_t>(color_type);
    buf[10] = 0;
    buf[11] = static_cast<std::uint8_t>(filter_type);
    buf[12] = static_cast<std::uint8_t>(interlace_type);
    WriteChunk(png_ptr, "IHDR", buf, sizeof(buf));

    if (png_ptr->do_filter == 0) {
        png_ptr->do_filter =
            (color_type == 3 || bit_depth < 8) ? 0x08 : 0xf8;
    }
    png_ptr->mode = 1;  // TERAMATI: ditimpa, bukan di-OR
}

void png_write_PLTE(png_struct* png_ptr, const png_color* palette,
                    int num_pal) {
    const std::uint8_t color_type = png_ptr->color_type;
    bool valid;
    if (color_type == 3)
        valid = (1u << png_ptr->bit_depth) >=
                static_cast<std::uint32_t>(num_pal);
    else
        valid = num_pal <= 256;
    if (valid &&
        ((png_ptr->mng_features_permitted & 1u) |
         static_cast<std::uint32_t>(num_pal)) == 0)
        valid = false;
    if (!valid) {
        if (color_type == 3) {
            png_error(png_ptr, "Invalid number of colors in palette");
        } else {
            png_warning(png_ptr, "Invalid number of colors in palette");
        }
        return;
    }
    if ((color_type & 2) == 0) {
        png_warning(
            png_ptr,
            "Ignoring request to write a PLTE chunk in grayscale PNG");
        return;
    }
    png_ptr->num_palette = static_cast<std::uint16_t>(num_pal);
    png_write_chunk_start(
        png_ptr, reinterpret_cast<const std::uint8_t*>("PLTE"),
        static_cast<std::uint32_t>(3 * num_pal));
    for (int i = 0; i < num_pal; ++i)
        png_write_chunk_data(
            png_ptr, reinterpret_cast<const std::uint8_t*>(&palette[i]), 3);
    png_write_chunk_end(png_ptr);
    png_ptr->mode |= 0x2u;
}

void png_compress_IDAT(png_struct* png_ptr, const std::uint8_t* input_data,
                       std::size_t input_size, int finish) {
    if (png_ptr->zowner != kIdat) {
        if (png_ptr->zbuffer_list == nullptr) {
            auto* buffer = static_cast<png_compression_buffer*>(
                png_malloc(png_ptr, png_ptr->zbuffer_size + 8u));
            png_ptr->zbuffer_list = buffer;
            buffer->next = nullptr;
        } else {
            // Bebaskan semua buffer kecuali kepala (TERAMATI).
            png_free_buffer_list(png_ptr,
                                 &png_ptr->zbuffer_list->next);
        }
        const int ret =
            png_deflate_claim(png_ptr, kIdat, png_image_size(png_ptr));
        if (ret != 0) {
            png_error(png_ptr, png_ptr->zstream.msg);
            return;
        }
        png_ptr->zstream.next_out = png_ptr->zbuffer_list->output;
        png_ptr->zstream.avail_out = png_ptr->zbuffer_size;
    }
    png_ptr->zstream.next_in = input_data;
    png_ptr->zstream.avail_in = 0;

    for (;;) {
        const std::size_t chunk =
            input_size < 0xffffffffu ? input_size : 0xffffffffu;
        input_size -= chunk;
        png_ptr->zstream.avail_in = static_cast<std::uint32_t>(chunk);
        const int ret =
            deflate(&png_ptr->zstream, input_size != 0 ? 0 : finish);
        input_size += png_ptr->zstream.avail_in;
        png_ptr->zstream.avail_in = 0;

        if (png_ptr->zstream.avail_out == 0) {
            // Buffer penuh: tulis sebagai satu chunk IDAT.
            std::uint8_t* output = png_ptr->zbuffer_list->output;
            const std::uint32_t size = png_ptr->zbuffer_size;
            if ((png_ptr->mode & 0x4u) == 0 &&
                png_ptr->compression_type == 0)
                FixZlibHeader(output, png_image_size(png_ptr));
            if (size != 0) {
                if ((size & 0x80000000u) != 0) {
                    png_error(png_ptr, "length exceeds PNG maximum");
                    return;
                }
                WriteChunk(png_ptr, "IDAT", output, size);
            }
            png_ptr->zstream.next_out = output;
            png_ptr->zstream.avail_out = size;
            png_ptr->mode |= 0x4u;
            if (finish != 0 && ret == 0) continue;
        }
        if (ret == 0) {
            if (input_size != 0) continue;
            if (finish == 4)  // Z_FINISH
                png_error(png_ptr, "Z_OK on Z_FINISH with output space");
            return;
        }
        if (finish != 4 || ret != 1) {  // bukan Z_STREAM_END
            png_zstream_error(png_ptr, ret);
            png_error(png_ptr, png_ptr->zstream.msg);
            return;
        }
        // Selesai: tulis sisa buffer.
        std::uint8_t* output = png_ptr->zbuffer_list->output;
        const std::uint32_t size =
            png_ptr->zbuffer_size - png_ptr->zstream.avail_out;
        if ((png_ptr->mode & 0x4u) == 0 &&
            png_ptr->compression_type == 0)
            FixZlibHeader(output, png_image_size(png_ptr));
        if (size != 0) {
            if ((size & 0x80000000u) != 0) {
                png_error(png_ptr, "length exceeds PNG maximum");
                return;
            }
            WriteChunk(png_ptr, "IDAT", output, size);
        }
        png_ptr->zstream.avail_out = 0;
        png_ptr->zstream.next_out = nullptr;
        png_ptr->zowner = 0;
        png_ptr->mode |= 0xcu;
        return;
    }
}

int png_deflate_claim(png_struct* png_ptr, std::uint32_t owner,
                      std::size_t input_size) {
    if (png_ptr->zowner != 0) {
        char message[64];
        png_save_uint_32(reinterpret_cast<std::uint8_t*>(message), owner);
        message[4] = ':';
        message[5] = ' ';
        png_save_uint_32(reinterpret_cast<std::uint8_t*>(message) + 6,
                         png_ptr->zowner);
        png_safecat(message, sizeof(message), 10, " using zstream");
        png_warning(png_ptr, message);
        if (png_ptr->zowner == kIdat) {
            png_ptr->zstream.msg = "in use by IDAT";
            return -2;
        }
        png_ptr->zowner = 0;
    }
    int level, method, window_bits, mem_level, strategy;
    if (owner == kIdat) {
        level = png_ptr->zlib_level;
        method = png_ptr->zlib_method;
        window_bits = png_ptr->zlib_window_bits;
        mem_level = png_ptr->zlib_mem_level;
        // flags bit0: strategi kustom; selain itu Z_FILTERED bila filter
        // bukan hanya NONE (do_filter != 0x08), TERAMATI.
        strategy = (png_ptr->flags & 1u) != 0
                       ? png_ptr->zlib_strategy
                       : (png_ptr->do_filter != 0x08 ? 1 : 0);
    } else {
        level = png_ptr->zlib_text_level;
        method = png_ptr->zlib_text_method;
        window_bits = png_ptr->zlib_text_window_bits;
        mem_level = png_ptr->zlib_text_mem_level;
        strategy = png_ptr->zlib_text_strategy;
    }
    if (input_size <= 16384) {
        // Kecilkan window agar pas dengan masukan + 262 (TERAMATI).
        // shortcut: window_bits di luar 1..31 tidak digeser (asli UB),
        // upgrade bila ada pemanggil dengan window_bits tak wajar.
        if (window_bits >= 1 && window_bits <= 31) {
            std::uint32_t window = 1u << (window_bits - 1);
            const std::size_t needed = input_size + 262;
            if (needed <= window) {
                for (;;) {
                    window >>= 1;
                    if (needed > window) break;
                    --window_bits;
                }
            }
        }
    }
    std::uint32_t flags = png_ptr->flags;
    if ((flags & 2u) != 0 &&
        (png_ptr->zlib_set_level != level ||
         png_ptr->zlib_set_method != method ||
         png_ptr->zlib_set_window_bits != window_bits ||
         png_ptr->zlib_set_mem_level != mem_level ||
         png_ptr->zlib_set_strategy != strategy)) {
        if (deflateEnd(&png_ptr->zstream) != 0)
            png_warning(png_ptr, "deflateEnd failed (ignored)");
        flags = png_ptr->flags & ~2u;
        png_ptr->flags = flags;
    }
    png_ptr->zstream.next_in = nullptr;
    png_ptr->zstream.avail_in = 0;
    png_ptr->zstream.next_out = nullptr;
    png_ptr->zstream.avail_out = 0;
    int ret;
    if ((flags & 2u) != 0) {
        ret = deflateReset(&png_ptr->zstream);
    } else {
        ret = deflateInit2_(&png_ptr->zstream, level, method, window_bits,
                            mem_level, strategy, "1.1.3",
                            static_cast<int>(sizeof(z_stream)));
        if (ret == 0) png_ptr->flags |= 2u;
    }
    if (ret != 0) {
        png_zstream_error(png_ptr, ret);
        return ret;
    }
    // Quirk TERAMATI: zlib_set_* tidak diperbarui di fungsi ini.
    png_ptr->zowner = owner;
    return 0;
}

std::size_t png_image_size(png_struct* png_ptr) {
    const std::uint32_t height = png_ptr->height;
    if (height >= 32768 || png_ptr->rowbytes >= 32768)
        return static_cast<std::size_t>(-1);
    if (png_ptr->interlaced == 0)
        return (png_ptr->rowbytes + 1) * height;
    std::size_t size = 0;
    for (int pass = 0; pass < 7; ++pass) {
        if (png_ptr->width <= kXStart[pass]) continue;
        const std::uint32_t iwidth =
            (png_ptr->width - kXStart[pass] + kXStep[pass] - 1) /
            kXStep[pass];
        const std::uint32_t iheight =
            height > kYStart[pass]
                ? (height - kYStart[pass] + kYStep[pass] - 1) /
                      kYStep[pass]
                : 0;
        size += (RowBytesFor(iwidth, png_ptr->pixel_depth) + 1) * iheight;
    }
    return size;
}

void png_write_IEND(png_struct* png_ptr) {
    WriteChunk(png_ptr, "IEND", nullptr, 0);
    // Quirk TERAMATI: mode disentuh tanpa cek NULL (crash bila NULL).
    png_ptr->mode |= 0x10u;
}

void png_write_gAMA_fixed(png_struct* png_ptr, std::int32_t gamma) {
    std::uint8_t buf[4];
    png_save_uint_32(buf, static_cast<std::uint32_t>(gamma));
    WriteChunk(png_ptr, "gAMA", buf, sizeof(buf));
}

void png_write_sRGB(png_struct* png_ptr, int intent) {
    if (intent >= 4)  // TERAMATI: perbandingan signed, negatif lolos
        png_warning(png_ptr, "Invalid sRGB rendering intent specified");
    const std::uint8_t buf = static_cast<std::uint8_t>(intent);
    WriteChunk(png_ptr, "sRGB", &buf, 1);
}

void png_write_iCCP(png_struct* png_ptr, const char* name,
                    const std::uint8_t* profile, std::uint32_t /*proflen*/) {
    // Quirk TERAMATI: argumen proflen diabaikan; panjang dibaca dari
    // 4 byte pertama profil (big-endian).
    if (profile == nullptr) {
        png_error(png_ptr, "No profile for iCCP chunk");
        return;
    }
    const std::uint32_t proflen =
        (std::uint32_t(profile[0]) << 24) |
        (std::uint32_t(profile[1]) << 16) |
        (std::uint32_t(profile[2]) << 8) | std::uint32_t(profile[3]);
    if (proflen <= 131) {
        png_error(png_ptr, "ICC profile too short");
        return;
    }
    if ((profile[3] & 3) != 0 && profile[8] >= 4) {
        png_error(png_ptr,
                  "ICC profile length invalid (not a multiple of 4)");
        return;
    }
    char keyword[80];
    const int keyword_len = png_check_keyword(png_ptr, name, keyword);
    if (keyword_len == 0) {
        png_error(png_ptr, "iCCP: invalid keyword");
        return;
    }
    keyword[keyword_len + 1] = 0;  // byte kompresi sesudah NUL keyword
    const std::uint32_t prefix_len =
        static_cast<std::uint32_t>(keyword_len) + 2;
    png_compression_state state;
    state.input = profile;
    state.input_size = proflen;
    state.output_size = 0;
    if (png_text_compress(png_ptr, ChunkName("iCCP"), &state,
                          prefix_len) != 0) {
        png_error(png_ptr, png_ptr->zstream.msg);
        return;
    }
    png_write_chunk_start(
        png_ptr, reinterpret_cast<const std::uint8_t*>("iCCP"),
        state.output_size + prefix_len);
    png_write_chunk_data(
        png_ptr, reinterpret_cast<const std::uint8_t*>(keyword),
        prefix_len);
    WriteCompressedBuffers(png_ptr, state);
    png_write_chunk_end(png_ptr);
}

int png_text_compress(png_struct* png_ptr, std::uint32_t owner,
                      png_compression_state* state,
                      std::uint32_t prefix_len) {
    int ret = png_deflate_claim(png_ptr, owner, state->input_size);
    if (ret != 0) return ret;
    std::size_t remaining = state->input_size;
    std::uint32_t capacity = 1024;
    png_compression_buffer** buffer_link = &png_ptr->zbuffer_list;
    png_ptr->zstream.avail_in = 0;
    png_ptr->zstream.next_out = state->output;
    png_ptr->zstream.avail_out = 1024;
    png_ptr->zstream.next_in = state->input;
    for (;;) {
        const std::size_t chunk =
            remaining < 0xffffffffu ? remaining : 0xffffffffu;
        remaining -= chunk;
        png_ptr->zstream.avail_in = static_cast<std::uint32_t>(chunk);
        if (png_ptr->zstream.avail_out == 0) {
            if (static_cast<std::int32_t>(capacity + prefix_len) < 0) {
                ret = -4;
                break;
            }
            png_compression_buffer* buffer = *buffer_link;
            if (buffer == nullptr) {
                buffer = static_cast<png_compression_buffer*>(
                    png_malloc_base(png_ptr, png_ptr->zbuffer_size + 8u));
                if (buffer == nullptr) {
                    ret = -4;
                    break;
                }
                buffer->next = nullptr;
                *buffer_link = buffer;
            }
            png_ptr->zstream.next_out = buffer->output;
            capacity += png_ptr->zbuffer_size;
            png_ptr->zstream.avail_out = png_ptr->zbuffer_size;
            buffer_link = &buffer->next;
        }
        ret = deflate(&png_ptr->zstream, remaining != 0 ? 0 : 4);
        remaining += png_ptr->zstream.avail_in;
        png_ptr->zstream.avail_in = 0;
        if (ret != 0) break;
    }
    const std::uint32_t output_size =
        capacity - png_ptr->zstream.avail_out;
    state->output_size = output_size;
    png_ptr->zstream.avail_out = 0;
    if (output_size + prefix_len >= 0x7fffffffu) {
        png_ptr->zowner = 0;
        png_ptr->zstream.msg = "compressed data too long";
        return -4;
    }
    png_zstream_error(png_ptr, ret);
    png_ptr->zowner = 0;
    if (ret != 1 || remaining != 0) return ret;
    FixZlibHeader(state->output, state->input_size);
    return 0;
}

void png_write_sPLT(png_struct* png_ptr, const png_sPLT_t* splt) {
    const std::size_t entry_size = splt->depth == 8 ? 6 : 10;
    char keyword[80];
    const int keyword_len =
        png_check_keyword(png_ptr, splt->name, keyword);
    if (keyword_len == 0) {
        png_error(png_ptr, "sPLT: invalid keyword");
        return;
    }
    png_write_chunk_start(
        png_ptr, reinterpret_cast<const std::uint8_t*>("sPLT"),
        static_cast<std::uint32_t>(keyword_len + 2 +
                                   entry_size * splt->nentries));
    png_write_chunk_data(
        png_ptr, reinterpret_cast<const std::uint8_t*>(keyword),
        static_cast<std::size_t>(keyword_len) + 1);
    png_write_chunk_data(png_ptr, &splt->depth, 1);
    for (int i = 0; i < splt->nentries; ++i) {
        const auto& e = splt->entries[i];
        std::uint8_t buf[10];
        if (splt->depth == 8) {
            buf[0] = static_cast<std::uint8_t>(e.red);
            buf[1] = static_cast<std::uint8_t>(e.green);
            buf[2] = static_cast<std::uint8_t>(e.blue);
            buf[3] = static_cast<std::uint8_t>(e.alpha);
            png_save_uint_16(buf + 4, e.frequency);
        } else {
            png_save_uint_16(buf, e.red);
            png_save_uint_16(buf + 2, e.green);
            png_save_uint_16(buf + 4, e.blue);
            png_save_uint_16(buf + 6, e.alpha);
            png_save_uint_16(buf + 8, e.frequency);
        }
        png_write_chunk_data(png_ptr, buf, entry_size);
    }
    png_write_chunk_end(png_ptr);
}

void png_write_sBIT(png_struct* png_ptr, const png_color_8* sig_bit,
                    int color_type) {
    std::uint8_t buf[4];
    std::size_t size;
    if ((color_type & 2) == 0) {
        if (sig_bit->gray == 0 ||
            sig_bit->gray > png_ptr->usr_bit_depth) {
            png_warning(png_ptr, "Invalid sBIT depth specified");
            return;
        }
        buf[0] = sig_bit->gray;
        size = 1;
    } else {
        const std::uint32_t max_depth =
            color_type == 3 ? 8 : png_ptr->usr_bit_depth;
        const std::uint8_t rgb[3] = {sig_bit->red, sig_bit->green,
                                     sig_bit->blue};
        for (int i = 0; i < 3; ++i) {
            if (static_cast<std::uint8_t>(rgb[i] - 1) >= max_depth) {
                png_warning(png_ptr, "Invalid sBIT depth specified");
                return;
            }
            buf[i] = rgb[i];
        }
        size = 3;
    }
    if ((color_type & 4) != 0) {
        if (sig_bit->alpha == 0 ||
            sig_bit->alpha > png_ptr->usr_bit_depth) {
            png_warning(png_ptr, "Invalid sBIT depth specified");
            return;
        }
        buf[size++] = sig_bit->alpha;
    }
    WriteChunk(png_ptr, "sBIT", buf, size);
}

void png_write_cHRM_fixed(png_struct* png_ptr, const png_xy* xy) {
    // Urutan TERAMATI: white, red, green, blue.
    std::uint8_t buf[32];
    png_save_int_32(buf, xy->whitex);
    png_save_int_32(buf + 4, xy->whitey);
    png_save_int_32(buf + 8, xy->redx);
    png_save_int_32(buf + 12, xy->redy);
    png_save_int_32(buf + 16, xy->greenx);
    png_save_int_32(buf + 20, xy->greeny);
    png_save_int_32(buf + 24, xy->bluex);
    png_save_int_32(buf + 28, xy->bluey);
    WriteChunk(png_ptr, "cHRM", buf, sizeof(buf));
}

void png_write_tRNS(png_struct* png_ptr, const std::uint8_t* trans_alpha,
                    const png_color_16* trans_color, int num_trans,
                    int color_type) {
    if (color_type == 3) {
        if (num_trans < 1 || png_ptr->num_palette < num_trans) {
            png_app_warning(
                png_ptr,
                "Invalid number of transparent colors specified");
            return;
        }
        png_write_chunk_start(
            png_ptr, reinterpret_cast<const std::uint8_t*>("tRNS"),
            static_cast<std::uint32_t>(num_trans));
        png_write_chunk_data(png_ptr, trans_alpha,
                             static_cast<std::size_t>(num_trans));
        png_write_chunk_end(png_ptr);
    } else if (color_type == 0) {
        if ((1u << png_ptr->bit_depth) <= trans_color->gray) {
            png_app_warning(
                png_ptr,
                "Ignoring attempt to write tRNS chunk out-of-range "
                "for bit_depth");
            return;
        }
        std::uint8_t buf[2];
        png_save_uint_16(buf, trans_color->gray);
        WriteChunk(png_ptr, "tRNS", buf, sizeof(buf));
    } else if (color_type == 2) {
        std::uint8_t buf[6];
        png_save_uint_16(buf, trans_color->red);
        png_save_uint_16(buf + 2, trans_color->green);
        png_save_uint_16(buf + 4, trans_color->blue);
        if (png_ptr->bit_depth == 8 &&
            (buf[0] | buf[2] | buf[4]) != 0) {
            png_app_warning(
                png_ptr,
                "Ignoring attempt to write 16-bit tRNS chunk when "
                "bit_depth is 8");
            return;
        }
        WriteChunk(png_ptr, "tRNS", buf, sizeof(buf));
    } else {
        png_app_warning(png_ptr,
                        "Can't write tRNS with an alpha channel");
    }
}

void png_write_bKGD(png_struct* png_ptr, const png_color_16* background,
                    int color_type) {
    if (color_type == 3) {
        const bool unchecked = png_ptr->num_palette == 0 &&
                               (png_ptr->mng_features_permitted & 1u) != 0;
        if (!unchecked && background->index >= png_ptr->num_palette) {
            png_warning(png_ptr, "Invalid background palette index");
            return;
        }
        WriteChunk(png_ptr, "bKGD", &background->index, 1);
    } else if ((color_type & 2) != 0) {
        std::uint8_t buf[6];
        png_save_uint_16(buf, background->red);
        png_save_uint_16(buf + 2, background->green);
        png_save_uint_16(buf + 4, background->blue);
        if (png_ptr->bit_depth == 8 &&
            (buf[0] | buf[2] | buf[4]) != 0) {
            png_warning(
                png_ptr,
                "Ignoring attempt to write 16-bit bKGD chunk when "
                "bit_depth is 8");
            return;
        }
        WriteChunk(png_ptr, "bKGD", buf, sizeof(buf));
    } else {
        if ((1u << png_ptr->bit_depth) <= background->gray) {
            png_warning(
                png_ptr,
                "Ignoring attempt to write bKGD chunk out-of-range "
                "for bit_depth");
            return;
        }
        std::uint8_t buf[2];
        png_save_uint_16(buf, background->gray);
        WriteChunk(png_ptr, "bKGD", buf, sizeof(buf));
    }
}

void png_write_eXIf(png_struct* png_ptr, const std::uint8_t* exif,
                    int num_exif) {
    png_write_chunk_start(
        png_ptr, reinterpret_cast<const std::uint8_t*>("eXIf"),
        static_cast<std::uint32_t>(num_exif));
    // TERAMATI: ditulis per byte; num_exif < 1 berarti tanpa data.
    for (int i = 0; i < num_exif; ++i)
        png_write_chunk_data(png_ptr, exif + i, 1);
    png_write_chunk_end(png_ptr);
}

void png_write_hIST(png_struct* png_ptr, const std::uint16_t* hist,
                    int num_hist) {
    if (png_ptr->num_palette < num_hist) {
        png_warning(png_ptr,
                    "Invalid number of histogram entries specified");
        return;
    }
    png_write_chunk_start(
        png_ptr, reinterpret_cast<const std::uint8_t*>("hIST"),
        static_cast<std::uint32_t>(2 * num_hist));
    for (int i = 0; i < num_hist; ++i) {
        std::uint8_t buf[2];
        png_save_uint_16(buf, hist[i]);
        png_write_chunk_data(png_ptr, buf, 2);
    }
    png_write_chunk_end(png_ptr);
}

void png_write_tEXt(png_struct* png_ptr, const char* key,
                    const char* text) {
    char keyword[80];
    const int keyword_len = png_check_keyword(png_ptr, key, keyword);
    if (keyword_len == 0) {
        png_error(png_ptr, "tEXt: invalid keyword");
        return;
    }
    std::size_t text_len = 0;
    if (text != nullptr && text[0] != 0) {
        text_len = std::strlen(text);
        if (text_len >
            0x7ffffffeu - static_cast<std::uint32_t>(keyword_len)) {
            png_error(png_ptr, "tEXt: text too long");
            return;
        }
    }
    png_write_chunk_start(
        png_ptr, reinterpret_cast<const std::uint8_t*>("tEXt"),
        static_cast<std::uint32_t>(keyword_len + 1 + text_len));
    png_write_chunk_data(
        png_ptr, reinterpret_cast<const std::uint8_t*>(keyword),
        static_cast<std::size_t>(keyword_len) + 1);
    png_write_chunk_data(
        png_ptr, reinterpret_cast<const std::uint8_t*>(text), text_len);
    png_write_chunk_end(png_ptr);
}

void png_write_zTXt(png_struct* png_ptr, const char* key, const char* text,
                    int compression) {
    if (compression == -1) {
        png_write_tEXt(png_ptr, key, text);
        return;
    }
    if (compression != 0) {
        png_error(png_ptr, "zTXt: invalid compression type");
        return;
    }
    char keyword[80];
    const int keyword_len = png_check_keyword(png_ptr, key, keyword);
    if (keyword_len == 0) {
        png_error(png_ptr, "zTXt: invalid keyword");
        return;
    }
    keyword[keyword_len + 1] = 0;
    const std::uint32_t prefix_len =
        static_cast<std::uint32_t>(keyword_len) + 2;
    png_compression_state state;
    state.input = reinterpret_cast<const std::uint8_t*>(text);
    state.input_size = text != nullptr ? std::strlen(text) : 0;
    state.output_size = 0;
    if (png_text_compress(png_ptr, ChunkName("zTXt"), &state,
                          prefix_len) != 0) {
        png_error(png_ptr, png_ptr->zstream.msg);
        return;
    }
    png_write_chunk_start(
        png_ptr, reinterpret_cast<const std::uint8_t*>("zTXt"),
        state.output_size + prefix_len);
    png_write_chunk_data(
        png_ptr, reinterpret_cast<const std::uint8_t*>(keyword),
        prefix_len);
    WriteCompressedBuffers(png_ptr, state);
    png_write_chunk_end(png_ptr);
}

void png_write_iTXt(png_struct* png_ptr, int compression, const char* key,
                    const char* lang, const char* lang_key,
                    const char* text) {
    char keyword[80];
    const int keyword_len = png_check_keyword(png_ptr, key, keyword);
    if (keyword_len == 0) {
        png_error(png_ptr, "iTXt: invalid keyword");
        return;
    }
    // TERAMATI: compression sah -1,0,1,2; terkompresi bila genap (0,2),
    // byte flag kompresi = (compression genap) ? 1 : 0.
    if (static_cast<unsigned>(compression + 1) >= 4) {
        png_error(png_ptr, "iTXt: invalid compression");
        return;
    }
    const bool compressed = ((compression + 1) & 1) != 0;
    keyword[keyword_len + 1] = compressed ? 1 : 0;
    keyword[keyword_len + 2] = 0;
    if (lang == nullptr) lang = "";
    if (lang_key == nullptr) lang_key = "";
    if (text == nullptr) text = "";
    const std::size_t lang_len = std::strlen(lang) + 1;
    const std::size_t lang_key_len = std::strlen(lang_key) + 1;
    const std::size_t text_len = std::strlen(text);
    // Prefix jenuh di 0x7fffffff (TERAMATI).
    std::uint32_t prefix_len;
    if (lang_len > 0x7ffffffcu - static_cast<std::uint32_t>(keyword_len))
        prefix_len = 0x7fffffffu;
    else
        prefix_len = static_cast<std::uint32_t>(keyword_len + 3 +
                                                lang_len);
    if (lang_key_len > 0x7fffffffu - prefix_len)
        prefix_len = 0x7fffffffu;
    else
        prefix_len += static_cast<std::uint32_t>(lang_key_len);

    png_compression_state state;
    state.input = reinterpret_cast<const std::uint8_t*>(text);
    state.input_size = text_len;
    state.output_size = 0;
    if (compressed) {
        if (png_text_compress(png_ptr, ChunkName("iTXt"), &state,
                              prefix_len) != 0) {
            png_error(png_ptr, png_ptr->zstream.msg);
            return;
        }
    } else {
        if (text_len > 0x7fffffffu - prefix_len) {
            png_error(png_ptr, "iTXt: uncompressed text too long");
            return;
        }
        state.output_size = static_cast<std::uint32_t>(text_len);
    }
    png_write_chunk_start(
        png_ptr, reinterpret_cast<const std::uint8_t*>("iTXt"),
        state.output_size + prefix_len);
    png_write_chunk_data(
        png_ptr, reinterpret_cast<const std::uint8_t*>(keyword),
        static_cast<std::size_t>(keyword_len) + 3);
    png_write_chunk_data(
        png_ptr, reinterpret_cast<const std::uint8_t*>(lang), lang_len);
    png_write_chunk_data(
        png_ptr, reinterpret_cast<const std::uint8_t*>(lang_key),
        lang_key_len);
    if (compressed)
        WriteCompressedBuffers(png_ptr, state);
    else
        png_write_chunk_data(
            png_ptr, reinterpret_cast<const std::uint8_t*>(text),
            state.output_size);
    png_write_chunk_end(png_ptr);
}

void png_write_oFFs(png_struct* png_ptr, std::int32_t x_offset,
                    std::int32_t y_offset, int unit_type) {
    if (unit_type >= 2)  // signed, TERAMATI
        png_warning(png_ptr, "Unrecognized unit type for oFFs chunk");
    std::uint8_t buf[9];
    png_save_int_32(buf, x_offset);
    png_save_int_32(buf + 4, y_offset);
    buf[8] = static_cast<std::uint8_t>(unit_type);
    WriteChunk(png_ptr, "oFFs", buf, sizeof(buf));
}

void png_write_pCAL(png_struct* png_ptr, const char* purpose,
                    std::int32_t X0, std::int32_t X1, int type, int nparams,
                    const char* units, char** params) {
    if (type >= 4) {  // signed, TERAMATI
        png_error(png_ptr, "Unrecognized equation type for pCAL chunk");
        return;
    }
    char keyword[80];
    const int keyword_len =
        png_check_keyword(png_ptr, purpose, keyword);
    if (keyword_len == 0) {
        png_error(png_ptr, "pCAL: invalid keyword");
        return;
    }
    const std::size_t units_len =
        std::strlen(units) + (nparams != 0 ? 1 : 0);
    std::size_t total = static_cast<std::size_t>(keyword_len) + 1 +
                        units_len + 10;
    auto* param_lens = static_cast<std::size_t*>(png_malloc(
        png_ptr,
        static_cast<std::size_t>(static_cast<std::int64_t>(nparams) *
                                 8)));
    for (int i = 0; i < nparams; ++i) {
        param_lens[i] =
            std::strlen(params[i]) + (i != nparams - 1 ? 1 : 0);
        total += param_lens[i];
    }
    png_write_chunk_start(
        png_ptr, reinterpret_cast<const std::uint8_t*>("pCAL"),
        static_cast<std::uint32_t>(total));
    png_write_chunk_data(
        png_ptr, reinterpret_cast<const std::uint8_t*>(keyword),
        static_cast<std::size_t>(keyword_len) + 1);
    std::uint8_t buf[10];
    png_save_int_32(buf, X0);
    png_save_int_32(buf + 4, X1);
    buf[8] = static_cast<std::uint8_t>(type);
    buf[9] = static_cast<std::uint8_t>(nparams);
    png_write_chunk_data(png_ptr, buf, sizeof(buf));
    png_write_chunk_data(
        png_ptr, reinterpret_cast<const std::uint8_t*>(units), units_len);
    for (int i = 0; i < nparams; ++i)
        png_write_chunk_data(
            png_ptr, reinterpret_cast<const std::uint8_t*>(params[i]),
            param_lens[i]);
    png_free(png_ptr, param_lens);
    png_write_chunk_end(png_ptr);
}

void png_write_sCAL_s(png_struct* png_ptr, int unit, const char* width,
                      const char* height) {
    const std::size_t width_len = std::strlen(width);
    const std::size_t height_len = std::strlen(height);
    const std::size_t total = width_len + height_len + 2;
    if (total >= 0x41) {
        png_warning(png_ptr, "Can't write sCAL (buffer too small)");
        return;
    }
    std::uint8_t buf[0x41];
    buf[0] = static_cast<std::uint8_t>(unit);
    std::memcpy(buf + 1, width, width_len + 1);
    std::memcpy(buf + 2 + width_len, height, height_len);
    WriteChunk(png_ptr, "sCAL", buf, total);
}

void png_write_pHYs(png_struct* png_ptr, std::uint32_t x_pixels_per_unit,
                    std::uint32_t y_pixels_per_unit, int unit_type) {
    if (unit_type >= 2)  // signed, TERAMATI
        png_warning(png_ptr, "Unrecognized unit type for pHYs chunk");
    std::uint8_t buf[9];
    png_save_uint_32(buf, x_pixels_per_unit);
    png_save_uint_32(buf + 4, y_pixels_per_unit);
    buf[8] = static_cast<std::uint8_t>(unit_type);
    WriteChunk(png_ptr, "pHYs", buf, sizeof(buf));
}

void png_write_tIME(png_struct* png_ptr, const png_time* mod_time) {
    // Quirk TERAMATI: minute tidak divalidasi.
    if (static_cast<unsigned>(mod_time->month - 1) > 11 ||
        static_cast<unsigned>(mod_time->day - 1) > 30 ||
        mod_time->hour > 23 || mod_time->second >= 61) {
        png_warning(png_ptr, "Invalid time specified for tIME chunk");
        return;
    }
    std::uint8_t buf[7];
    png_save_uint_16(buf, mod_time->year);
    buf[2] = mod_time->month;
    buf[3] = mod_time->day;
    buf[4] = mod_time->hour;
    buf[5] = mod_time->minute;
    buf[6] = mod_time->second;
    WriteChunk(png_ptr, "tIME", buf, sizeof(buf));
}

void png_write_start_row(png_struct* png_ptr) {
    const std::uint32_t usr_pixel_depth =
        std::uint32_t(png_ptr->usr_bit_depth) * png_ptr->usr_channels;
    const std::size_t buf_size =
        RowBytesFor(png_ptr->width, usr_pixel_depth) + 1;
    png_ptr->transformed_pixel_depth = png_ptr->pixel_depth;
    png_ptr->maximum_pixel_depth =
        static_cast<std::uint8_t>(usr_pixel_depth);
    png_ptr->row_buf =
        static_cast<std::uint8_t*>(png_malloc(png_ptr, buf_size));

    std::uint8_t do_filter = png_ptr->do_filter;
    if (png_ptr->height == 1) do_filter &= 0x1f;
    if (png_ptr->width == 1) do_filter &= 0x2f;
    if (do_filter == 0) do_filter = 0x08;
    png_ptr->row_buf[0] = 0;
    png_ptr->do_filter = do_filter;

    if ((do_filter & 0xf0) != 0 && png_ptr->try_row == nullptr) {
        png_ptr->try_row =
            static_cast<std::uint8_t*>(png_malloc(png_ptr, buf_size));
        int count = 0;
        for (int bit = 4; bit < 8; ++bit)
            if ((do_filter & (1u << bit)) != 0) ++count;
        if (count >= 2)
            png_ptr->tst_row = static_cast<std::uint8_t*>(
                png_malloc(png_ptr, buf_size));
    }
    if ((do_filter & 0xe0) != 0)
        png_ptr->prev_row =
            static_cast<std::uint8_t*>(png_calloc(png_ptr, buf_size));

    if (png_ptr->interlaced != 0 &&
        (png_ptr->transformations & 2u) == 0) {
        png_ptr->num_rows = (png_ptr->height + 7) / 8;
        png_ptr->usr_width = (png_ptr->width + 7) / 8;
    } else {
        png_ptr->num_rows = png_ptr->height;
        png_ptr->usr_width = png_ptr->width;
    }
}

void png_write_finish_row(png_struct* png_ptr) {
    if (++png_ptr->row_number < png_ptr->num_rows) return;
    if (png_ptr->interlaced == 0) {
        png_compress_IDAT(png_ptr, nullptr, 0, 4);
        return;
    }
    png_ptr->row_number = 0;
    int pass = png_ptr->pass;
    if ((png_ptr->transformations & 2u) == 0) {
        for (;;) {
            ++pass;
            if (pass > 6) break;
            const std::uint32_t width_num = png_ptr->width +
                                            kXStep[pass] - 1 -
                                            kXStart[pass];
            const std::uint32_t height_num = png_ptr->height +
                                             kYStep[pass] - 1 -
                                             kYStart[pass];
            png_ptr->usr_width = width_num / kXStep[pass];
            png_ptr->num_rows = height_num / kYStep[pass];
            if (height_num < kYStep[pass]) continue;
            if (width_num < kXStep[pass]) continue;
            break;
        }
    } else {
        ++pass;
    }
    png_ptr->pass = static_cast<std::uint8_t>(pass);
    if (pass > 6) {
        png_compress_IDAT(png_ptr, nullptr, 0, 4);
        return;
    }
    if (png_ptr->prev_row != nullptr) {
        const std::uint32_t usr_pixel_depth =
            std::uint32_t(png_ptr->usr_bit_depth) *
            png_ptr->usr_channels;
        std::memset(png_ptr->prev_row, 0,
                    RowBytesFor(png_ptr->width, usr_pixel_depth) + 1);
    }
}

void png_do_write_interlace(png_row_info* row_info, std::uint8_t* row,
                            int pass) {
    if (pass > 5) return;
    // shortcut: pass negatif dikembalikan (asli mengindeks tabel dengan
    // indeks negatif), upgrade bila ada pemanggil pass negatif yang sah.
    if (pass < 0) return;
    const std::uint32_t width = row_info->width;
    const std::uint32_t x_start = kXStart[pass];
    const std::uint32_t x_step = kXStep[pass];
    if (width > x_start) {
        const std::uint8_t pixel_depth = row_info->pixel_depth;
        if (pixel_depth == 1 || pixel_depth == 2 || pixel_depth == 4) {
            const std::uint32_t mask = (1u << pixel_depth) - 1;
            std::uint8_t out = 0;
            int shift = 8 - pixel_depth;
            std::size_t out_index = 0;
            for (std::uint32_t col = x_start; col < width;
                 col += x_step) {
                const std::uint32_t bit_pos = col * pixel_depth;
                const std::uint32_t value =
                    (row[bit_pos / 8] >>
                     (8 - pixel_depth - (bit_pos % 8))) &
                    mask;
                out |= static_cast<std::uint8_t>(value << shift);
                if (shift == 0) {
                    row[out_index++] = out;
                    out = 0;
                    shift = 8 - pixel_depth;
                } else {
                    shift -= pixel_depth;
                }
            }
            if (shift != 8 - pixel_depth) row[out_index] = out;
        } else {
            const std::size_t bytes = pixel_depth / 8;
            std::size_t out_index = 0;
            for (std::uint32_t col = x_start; col < width;
                 col += x_step) {
                std::uint8_t* src = row + col * bytes;
                std::uint8_t* dst = row + out_index;
                if (dst != src) std::memcpy(dst, src, bytes);
                out_index += bytes;
            }
        }
    }
    row_info->width = (width + x_step - 1 - x_start) / x_step;
    row_info->rowbytes =
        RowBytesFor(row_info->width, row_info->pixel_depth);
}

namespace {

// Jumlah MSAD: |byte bertanda| per byte terfilter (TERAMATI).
inline std::size_t MsadByte(std::uint8_t v) {
    return v < 128 ? v : 256u - v;
}

// Hitung satu filter ke try_row; kembalikan jumlah MSAD, berhenti dini
// bila jumlah melampaui best (TERAMATI: buffer sisa tidak diisi).
static std::size_t ApplyFilter(png_struct* png_ptr, const png_row_info* row_info,
                        int filter, std::size_t best) {
    const std::size_t rowbytes = row_info->rowbytes;
    const std::uint32_t bpp = (row_info->pixel_depth + 7) / 8;
    std::uint8_t* try_row = png_ptr->try_row;
    const std::uint8_t* row = png_ptr->row_buf + 1;
    const std::uint8_t* prev = png_ptr->prev_row != nullptr
                                   ? png_ptr->prev_row + 1
                                   : nullptr;
    try_row[0] = static_cast<std::uint8_t>(filter);
    std::size_t sum = 0;
    for (std::size_t i = 0; i < rowbytes; ++i) {
        const int left = i >= bpp ? row[i - bpp] : 0;
        const int up = prev != nullptr ? prev[i] : 0;
        const int up_left =
            (prev != nullptr && i >= bpp) ? prev[i - bpp] : 0;
        int predictor;
        switch (filter) {
            case 1: predictor = left; break;              // SUB
            case 2: predictor = up; break;                // UP
            case 3: predictor = (left + up) / 2; break;   // AVG
            default: {                                    // PAETH
                const int pa = up > up_left ? up - up_left
                                            : up_left - up;
                const int pb = left > up_left ? left - up_left
                                              : up_left - left;
                const int pc_raw = left + up - 2 * up_left;
                const int pc = pc_raw < 0 ? -pc_raw : pc_raw;
                predictor = (pa <= pb && pa <= pc) ? left
                            : (pb <= pc)           ? up
                                                   : up_left;
                break;
            }
        }
        const std::uint8_t v =
            static_cast<std::uint8_t>(row[i] - predictor);
        try_row[1 + i] = v;
        sum += MsadByte(v);
        if (sum > best) break;
    }
    return sum;
}

}  // namespace

void png_write_find_filter(png_struct* png_ptr, png_row_info* row_info) {
    const std::size_t rowbytes = row_info->rowbytes;
    std::uint32_t do_filter = png_ptr->do_filter;
    // Baris raksasa: hanya filter terendah yang dicoba (TERAMATI).
    if (rowbytes >= 0x1ffffffffffffffull)
        do_filter &= ~do_filter + 1u;
    std::size_t best = static_cast<std::size_t>(-257);
    std::uint8_t* best_row = png_ptr->row_buf;

    if ((do_filter & 0x08) != 0 && do_filter != 0x08) {
        best = 0;
        for (std::size_t i = 0; i < rowbytes; ++i)
            best += MsadByte(png_ptr->row_buf[1 + i]);
    }
    static constexpr struct {
        std::uint32_t bit;
        int filter;
    } kFilters[4] = {{0x10, 1}, {0x20, 2}, {0x40, 3}, {0x80, 4}};
    for (const auto& f : kFilters) {
        if ((do_filter & f.bit) == 0) continue;
        if (do_filter == f.bit) {
            // Satu-satunya filter: tanpa penilaian (TERAMATI).
            ApplyFilter(png_ptr, row_info, f.filter,
                        static_cast<std::size_t>(-1));
            best_row = png_ptr->try_row;
            break;
        }
        const std::size_t sum = ApplyFilter(png_ptr, row_info, f.filter,
                                            best);
        if (sum < best) {
            best = sum;
            if (png_ptr->tst_row != nullptr) {
                std::uint8_t* tmp = png_ptr->try_row;
                png_ptr->try_row = png_ptr->tst_row;
                png_ptr->tst_row = tmp;
                best_row = png_ptr->tst_row;
            } else {
                best_row = png_ptr->try_row;
            }
        }
    }

    png_compress_IDAT(png_ptr, best_row, rowbytes + 1, 0);
    if (png_ptr->prev_row != nullptr) {
        std::uint8_t* tmp = png_ptr->prev_row;
        png_ptr->prev_row = png_ptr->row_buf;
        png_ptr->row_buf = tmp;
    }
    png_write_finish_row(png_ptr);
    const std::uint32_t flush_rows = png_ptr->flush_rows + 1;
    png_ptr->flush_rows = flush_rows;
    if (png_ptr->flush_dist - 1 < flush_rows)
        png_write_flush(png_ptr);
}

}  // extern "C"
