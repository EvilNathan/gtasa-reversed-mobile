// libpng 1.0.12 chunk L20_libpng — lihat L20PngMisc.h untuk asal-usul.
// Semua quirk di bawah TERAMATI dari disassembly; shortcut ditandai.

#include "L20PngMisc.h"

#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

// mode bits (nilai TERAMATI; nama INFERENSI dari png.h upstream)
constexpr uint32 kModeHaveIHDR = 0x01;
constexpr uint32 kModeHavePLTE = 0x02;
constexpr uint32 kModeHaveIDATSeen = 0x04; // diset saat header IDAT dibaca
constexpr uint32 kModeHaveIDAT = 0x08;     // diset sesudah IDAT selesai (CRC)
constexpr uint32 kModeHaveChunkHeader = 0x100;
constexpr uint32 kModeAfterIDAT = 0x2000;

constexpr uint32 kFlagZstreamEnded = 0x08;

// transformations bits (nilai TERAMATI; nama INFERENSI)
constexpr uint32 kTransBGR = 0x00001;
constexpr uint32 kTransInterlace = 0x00002;
constexpr uint32 kTransPack = 0x00004;
constexpr uint32 kTransShift = 0x00008;
constexpr uint32 kTransSwap = 0x00010;
constexpr uint32 kTransInvertMono = 0x00020;
constexpr uint32 kTransStripAlpha = 0x08000;
constexpr uint32 kTransPackswap = 0x10000;
constexpr uint32 kTransSwapAlpha = 0x20000;
constexpr uint32 kTransInvertAlpha = 0x80000;
constexpr uint32 kTransUserTransform = 0x100000;

constexpr uint32 ChunkName(char a, char b, char c, char d) {
    return (static_cast<uint32>(static_cast<unsigned char>(a)) << 24) |
           (static_cast<uint32>(static_cast<unsigned char>(b)) << 16) |
           (static_cast<uint32>(static_cast<unsigned char>(c)) << 8) |
           static_cast<uint32>(static_cast<unsigned char>(d));
}

std::size_t RowBytesFor(uint32 width, uint8 pixel_depth) {
    if (pixel_depth < 8)
        return (static_cast<std::size_t>(width) * pixel_depth + 7) >> 3;
    return static_cast<std::size_t>(width) * (pixel_depth >> 3);
}

} // namespace

// ================= pngmem.c =================

extern "C" void png_destroy_png_struct(L20PngStruct* png_ptr) {
    if (png_ptr == nullptr)
        return;
    // Salin struct, nol-kan aslinya, bebaskan lewat free_fn salinan
    // (argumen pertama = alamat salinan di stack, TERAMATI), lalu
    // png_free_jmpbuf(&salinan).
    L20PngStruct copy;
    std::memcpy(&copy, png_ptr, sizeof(copy));
    std::memset(png_ptr, 0, sizeof(*png_ptr));
    if (copy.free_fn != nullptr)
        copy.free_fn(&copy, png_ptr);
    else
        std::free(png_ptr);
    png_free_jmpbuf(&copy);
}

extern "C" void png_free(L20PngStruct* png_ptr, void* ptr) {
    if (png_ptr == nullptr || ptr == nullptr)
        return;
    if (png_ptr->free_fn != nullptr)
        png_ptr->free_fn(png_ptr, ptr);
    else
        std::free(ptr);
}

extern "C" void* png_calloc(L20PngStruct* png_ptr, std::size_t size) {
    if (png_ptr == nullptr)
        return nullptr;
    void* ret = nullptr;
    if (size != 0) {
        ret = png_ptr->malloc_fn != nullptr
                  ? png_ptr->malloc_fn(png_ptr, size)
                  : std::malloc(size);
        if (ret != nullptr) {
            std::memset(ret, 0, size);
            return ret;
        }
    }
    png_error(png_ptr, "Out of memory");
}

extern "C" void* png_malloc(L20PngStruct* png_ptr, std::size_t size) {
    if (png_ptr == nullptr)
        return nullptr;
    if (size != 0) {
        void* ret = png_ptr->malloc_fn != nullptr
                        ? png_ptr->malloc_fn(png_ptr, size)
                        : std::malloc(size);
        if (ret != nullptr)
            return ret;
    }
    png_error(png_ptr, "Out of memory");
}

extern "C" void* png_malloc_base(L20PngStruct* png_ptr, std::size_t size) {
    if (size == 0)
        return nullptr;
    if (png_ptr == nullptr || png_ptr->malloc_fn == nullptr)
        return std::malloc(size);
    return png_ptr->malloc_fn(png_ptr, size);
}

extern "C" void* png_malloc_array(L20PngStruct* png_ptr, int elements,
                                  std::size_t element_size) {
    if (elements < 1 || element_size == 0)
        png_error(png_ptr, "internal error: array alloc");
    if (static_cast<std::size_t>(-1) / element_size <
        static_cast<std::size_t>(elements))
        return nullptr;
    std::size_t total = static_cast<std::size_t>(elements) * element_size;
    if (total == 0)
        return nullptr;
    if (png_ptr == nullptr || png_ptr->malloc_fn == nullptr)
        return std::malloc(total);
    return png_ptr->malloc_fn(png_ptr, total);
}

extern "C" void* png_realloc_array(L20PngStruct* png_ptr, void* old_ptr,
                                   int old_elements, int add_elements,
                                   std::size_t element_size) {
    if (old_elements < 0 || add_elements < 1 || element_size == 0 ||
        (old_ptr == nullptr && old_elements >= 1))
        png_error(png_ptr, "internal error: array realloc");
    if (INT_MAX - old_elements < add_elements)
        return nullptr;
    std::size_t total_elements =
        static_cast<std::size_t>(old_elements + add_elements);
    if (static_cast<std::size_t>(-1) / element_size < total_elements)
        return nullptr;
    std::size_t total = total_elements * element_size;
    if (total == 0)
        return nullptr;
    void* ret = (png_ptr == nullptr || png_ptr->malloc_fn == nullptr)
                    ? std::malloc(total)
                    : png_ptr->malloc_fn(png_ptr, total);
    if (ret == nullptr)
        return nullptr;
    // old_ptr TIDAK dibebaskan di sini (TERAMATI; pemanggil yang bebas).
    if (old_elements >= 1)
        std::memcpy(ret, old_ptr,
                    static_cast<std::size_t>(old_elements) * element_size);
    std::memset(static_cast<unsigned char*>(ret) +
                    static_cast<std::size_t>(old_elements) * element_size,
                0, static_cast<std::size_t>(add_elements) * element_size);
    return ret;
}

extern "C" void* png_malloc_default(L20PngStruct* png_ptr, std::size_t size) {
    if (png_ptr == nullptr)
        return nullptr;
    if (size != 0) {
        void* ret = std::malloc(size);
        if (ret != nullptr)
            return ret;
    }
    // Huruf kapital berbeda dari png_malloc (TERAMATI string binary).
    png_error(png_ptr, "Out of Memory");
}

extern "C" void* png_malloc_warn(L20PngStruct* png_ptr, std::size_t size) {
    if (png_ptr == nullptr)
        return nullptr;
    if (size != 0) {
        void* ret = png_ptr->malloc_fn != nullptr
                        ? png_ptr->malloc_fn(png_ptr, size)
                        : std::malloc(size);
        if (ret != nullptr)
            return ret;
    }
    png_warning(png_ptr, "Out of memory");
    return nullptr;
}

extern "C" void png_free_default(L20PngStruct* png_ptr, void* ptr) {
    if (png_ptr != nullptr && ptr != nullptr)
        std::free(ptr);
}

extern "C" void png_set_mem_fn(L20PngStruct* png_ptr, void* mem_ptr,
                               L20PngMallocFn malloc_fn,
                               L20PngFreeFn free_fn) {
    if (png_ptr == nullptr)
        return;
    png_ptr->mem_ptr = mem_ptr;
    png_ptr->malloc_fn = malloc_fn;
    png_ptr->free_fn = free_fn;
}

extern "C" void* png_get_mem_ptr(L20PngStruct* png_ptr) {
    if (png_ptr == nullptr)
        return nullptr;
    return png_ptr->mem_ptr;
}

// ================= pngpread.c =================

extern "C" void png_push_restore_buffer(L20PngStruct* png_ptr,
                                        unsigned char* buffer,
                                        std::size_t buffer_size) {
    png_ptr->buffer_ptr = buffer;
    png_ptr->current_buffer_size = buffer_size;
    png_ptr->buffer = buffer;
    png_ptr->buffer_size = png_ptr->save_buffer_size + buffer_size;
}

extern "C" void png_process_data(L20PngStruct* png_ptr,
                                 L20PngInfo* info_ptr,
                                 unsigned char* buffer,
                                 std::size_t buffer_size) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    png_push_restore_buffer(png_ptr, buffer, buffer_size);
    while (png_ptr->buffer_size != 0) {
        switch (png_ptr->process_mode) {
        case 0:
            png_push_read_sig(png_ptr, info_ptr);
            break;
        case 1:
            png_push_read_chunk(png_ptr, info_ptr);
            break;
        case 2:
            png_push_read_IDAT(png_ptr);
            break;
        default:
            png_ptr->buffer_size = 0;
            return;
        }
    }
}

extern "C" void png_process_some_data(L20PngStruct* png_ptr,
                                      L20PngInfo* info_ptr) {
    if (png_ptr == nullptr)
        return;
    switch (png_ptr->process_mode) {
    case 0:
        png_push_read_sig(png_ptr, info_ptr);
        break;
    case 1:
        png_push_read_chunk(png_ptr, info_ptr);
        break;
    case 2:
        png_push_read_IDAT(png_ptr);
        break;
    default:
        png_ptr->buffer_size = 0;
        break;
    }
}

extern "C" std::size_t png_process_data_pause(L20PngStruct* png_ptr,
                                              int save) {
    if (png_ptr == nullptr)
        return 0;
    if (save != 0) {
        png_push_save_buffer(png_ptr);
        return 0;
    }
    std::size_t remaining = png_ptr->buffer_size;
    std::size_t save_size = png_ptr->save_buffer_size;
    png_ptr->buffer_size = 0;
    // Perbandingan unsigned TERAMATI: hanya positif yang dikembalikan.
    return remaining > save_size ? remaining - save_size : 0;
}

extern "C" void png_push_save_buffer(L20PngStruct* png_ptr) {
    if (png_ptr->save_buffer_size != 0 &&
        png_ptr->save_buffer_ptr != png_ptr->save_buffer) {
        // Asli memakai memcpy (bukan memmove) — shortcut berkomentar:
        // daerah sumber/tujuan bisa tumpang tindih secara teori.
        std::memcpy(png_ptr->save_buffer, png_ptr->save_buffer_ptr,
                    png_ptr->save_buffer_size);
    }
    if (png_ptr->current_buffer_size + png_ptr->save_buffer_size >
        png_ptr->save_buffer_max) {
        if (png_ptr->save_buffer_size >
            static_cast<std::size_t>(-1) - 256 -
                png_ptr->current_buffer_size)
            png_error(png_ptr, "Potential overflow of save_buffer");
        unsigned char* old_buffer = png_ptr->save_buffer;
        std::size_t new_size = png_ptr->current_buffer_size +
                               png_ptr->save_buffer_size + 256;
        png_ptr->save_buffer = static_cast<unsigned char*>(
            png_malloc_warn(png_ptr, new_size));
        if (png_ptr->save_buffer == nullptr) {
            png_free(png_ptr, old_buffer);
            png_error(png_ptr, "Insufficient memory for save_buffer");
        }
        if (png_ptr->save_buffer_size != 0) {
            if (old_buffer != nullptr)
                std::memcpy(png_ptr->save_buffer, old_buffer,
                            png_ptr->save_buffer_size);
            else
                png_error(png_ptr, "save_buffer error");
        }
        png_free(png_ptr, old_buffer);
        png_ptr->save_buffer_max = new_size;
    }
    if (png_ptr->current_buffer_size != 0) {
        std::memcpy(png_ptr->save_buffer + png_ptr->save_buffer_size,
                    png_ptr->buffer, png_ptr->current_buffer_size);
        png_ptr->save_buffer_size += png_ptr->current_buffer_size;
        png_ptr->current_buffer_size = 0;
    }
    png_ptr->buffer_size = 0;
    png_ptr->save_buffer_ptr = png_ptr->save_buffer;
}

extern "C" int png_process_data_skip(L20PngStruct* png_ptr) {
    png_app_warning(
        png_ptr,
        "png_process_data_skip is not implemented in any current version "
        "of libpng");
    return 0;
}

extern "C" void png_push_fill_buffer(L20PngStruct* png_ptr,
                                     unsigned char* buffer,
                                     std::size_t length) {
    if (png_ptr == nullptr)
        return;
    if (png_ptr->save_buffer_size != 0) {
        std::size_t n = png_ptr->save_buffer_size > length
                            ? length
                            : png_ptr->save_buffer_size;
        std::memcpy(buffer, png_ptr->save_buffer_ptr, n);
        length -= n;
        buffer += n;
        png_ptr->buffer_size -= n;
        png_ptr->save_buffer_size -= n;
        png_ptr->save_buffer_ptr += n;
    }
    if (length != 0 && png_ptr->current_buffer_size != 0) {
        std::size_t n = length < png_ptr->current_buffer_size
                            ? length
                            : png_ptr->current_buffer_size;
        std::memcpy(buffer, png_ptr->buffer, n);
        png_ptr->buffer_size -= n;
        png_ptr->current_buffer_size -= n;
        png_ptr->buffer += n;
    }
}

extern "C" void png_push_read_sig(L20PngStruct* png_ptr,
                                  L20PngInfo* info_ptr) {
    std::size_t num_to_check = 8 - png_ptr->sig_bytes;
    if (png_ptr->buffer_size < num_to_check)
        num_to_check = png_ptr->buffer_size;
    png_push_fill_buffer(png_ptr,
                         info_ptr->signature + png_ptr->sig_bytes,
                         num_to_check);
    std::size_t sig_bytes = png_ptr->sig_bytes;
    png_ptr->sig_bytes =
        static_cast<uint8>(sig_bytes + num_to_check);
    if (png_sig_cmp(info_ptr->signature, sig_bytes, num_to_check) != 0) {
        // Cabang TERAMATI: sig_bytes lama > 3 langsung error ASCII;
        // selain itu cek ulang tanpa 4 byte terakhir (bisa underflow
        // size_t bila num_to_check < 4, dipertahankan apa adanya).
        if (sig_bytes > 3 ||
            png_sig_cmp(info_ptr->signature, sig_bytes,
                        num_to_check - 4) == 0)
            png_error(png_ptr, "PNG file corrupted by ASCII conversion");
        png_error(png_ptr, "Not a PNG file");
    }
    if (png_ptr->sig_bytes >= 8)
        png_ptr->process_mode = 1;
}

extern "C" void png_push_have_info(L20PngStruct* png_ptr,
                                   L20PngInfo* info_ptr) {
    if (png_ptr->info_fn != nullptr)
        png_ptr->info_fn(png_ptr, info_ptr);
}

extern "C" void png_push_have_end(L20PngStruct* png_ptr,
                                  L20PngInfo* info_ptr) {
    if (png_ptr->end_fn != nullptr)
        png_ptr->end_fn(png_ptr, info_ptr);
}

extern "C" void png_push_have_row(L20PngStruct* png_ptr,
                                  unsigned char* row) {
    if (png_ptr->row_fn != nullptr)
        png_ptr->row_fn(png_ptr, row, png_ptr->row_number, png_ptr->pass);
}

extern "C" void png_push_read_chunk(L20PngStruct* png_ptr,
                                    L20PngInfo* info_ptr) {
    if ((png_ptr->mode & kModeHaveChunkHeader) == 0) {
        if (png_ptr->buffer_size <= 7) {
            png_push_save_buffer(png_ptr);
            return;
        }
        unsigned char buf[8];
        png_push_fill_buffer(png_ptr, buf, 4);
        png_ptr->chunk_size = png_get_uint_31(png_ptr, buf);
        png_reset_crc(png_ptr);
        png_crc_read(png_ptr, buf, 4);
        png_ptr->chunk_name = ChunkName(static_cast<char>(buf[0]),
                                        static_cast<char>(buf[1]),
                                        static_cast<char>(buf[2]),
                                        static_cast<char>(buf[3]));
        png_check_chunk_name(png_ptr, png_ptr->chunk_name);
        png_check_chunk_length(png_ptr, png_ptr->chunk_size);
        png_ptr->mode |= kModeHaveChunkHeader;
    }

    uint32 chunk_name = png_ptr->chunk_name;
    // Perbandingan buffer_size < chunk_size+4 memakai aritmetika
    // 32-bit untuk chunk_size+4 (TERAMATI, bisa wrap).
    auto need_more = [&]() {
        return png_ptr->buffer_size <
               static_cast<std::size_t>(png_ptr->chunk_size + 4);
    };
    auto finish_chunk = [&]() {
        png_ptr->mode &= ~kModeHaveChunkHeader;
    };

    if (chunk_name == ChunkName('I', 'D', 'A', 'T')) {
        if ((png_ptr->mode & kModeHaveIDAT) != 0)
            png_ptr->mode |= kModeAfterIDAT;
        if ((png_ptr->mode & kModeHaveIHDR) == 0)
            png_error(png_ptr, "Missing IHDR before IDAT");
        if ((png_ptr->mode & kModeHavePLTE) == 0 &&
            png_ptr->color_type == 3)
            png_error(png_ptr, "Missing PLTE before IDAT");
        png_ptr->process_mode = 2;
        // IDAT kosong sesudah IDAT pertama dilewati diam-diam,
        // header tetap terpasang (TERAMATI).
        if ((png_ptr->mode & (kModeAfterIDAT | kModeHaveIDATSeen)) ==
                kModeHaveIDATSeen &&
            png_ptr->chunk_size == 0)
            return;
        uint32 old_mode = png_ptr->mode;
        png_ptr->mode |= kModeHaveIDATSeen;
        if ((old_mode & kModeHaveIDAT) != 0)
            png_benign_error(png_ptr, "Too many IDATs found");
        // Jatuh ke penanganan unknown di bawah (TERAMATI).
    } else if (chunk_name == ChunkName('I', 'E', 'N', 'D')) {
        if (need_more()) {
            png_push_save_buffer(png_ptr);
            return;
        }
        png_handle_IEND(png_ptr, info_ptr, png_ptr->chunk_size);
        png_ptr->process_mode = 6;
        png_push_have_end(png_ptr, info_ptr);
        finish_chunk();
        return;
    } else if (chunk_name == ChunkName('I', 'H', 'D', 'R')) {
        if (png_ptr->chunk_size != 13)
            png_error(png_ptr, "Invalid IHDR length");
        if (png_ptr->buffer_size <= 16) {
            png_push_save_buffer(png_ptr);
            return;
        }
        png_handle_IHDR(png_ptr, info_ptr, 13);
        finish_chunk();
        return;
    }

    int keep = png_chunk_unknown_handling(png_ptr, chunk_name);
    if (keep != 0) {
        if (need_more()) {
            png_push_save_buffer(png_ptr);
            return;
        }
        png_handle_unknown(png_ptr, info_ptr, png_ptr->chunk_size, keep);
        if (chunk_name == ChunkName('P', 'L', 'T', 'E'))
            png_ptr->mode |= kModeHavePLTE;
        finish_chunk();
        return;
    }

    if (chunk_name == ChunkName('P', 'L', 'T', 'E')) {
        if (need_more()) {
            png_push_save_buffer(png_ptr);
            return;
        }
        png_handle_PLTE(png_ptr, info_ptr, png_ptr->chunk_size);
        finish_chunk();
        return;
    }
    if (chunk_name == ChunkName('I', 'D', 'A', 'T')) {
        png_ptr->process_mode = 2;
        png_ptr->idat_size = png_ptr->chunk_size;
        png_push_have_info(png_ptr, info_ptr);
        png_ptr->zstream.avail_out = static_cast<uint32>(
            RowBytesFor(png_ptr->width, png_ptr->pixel_depth) + 1);
        png_ptr->zstream.next_out = png_ptr->row_buf;
        // Header TIDAK dibersihkan di jalur ini (TERAMATI).
        return;
    }

    using Handler = void (*)(L20PngStruct*, L20PngInfo*, uint32);
    Handler handler = nullptr;
    if (chunk_name == ChunkName('c', 'H', 'R', 'M'))
        handler = png_handle_cHRM;
    else if (chunk_name == ChunkName('s', 'B', 'I', 'T'))
        handler = png_handle_sBIT;
    else if (chunk_name == ChunkName('g', 'A', 'M', 'A'))
        handler = png_handle_gAMA;
    else if (chunk_name == ChunkName('s', 'R', 'G', 'B'))
        handler = png_handle_sRGB;
    else if (chunk_name == ChunkName('i', 'C', 'C', 'P'))
        handler = png_handle_iCCP;
    else if (chunk_name == ChunkName('t', 'E', 'X', 't'))
        handler = png_handle_tEXt;
    else if (chunk_name == ChunkName('p', 'H', 'Y', 's'))
        handler = png_handle_pHYs;
    else if (chunk_name == ChunkName('o', 'F', 'F', 's'))
        handler = png_handle_oFFs;
    else if (chunk_name == ChunkName('p', 'C', 'A', 'L'))
        handler = png_handle_pCAL;
    else if (chunk_name == ChunkName('z', 'T', 'X', 't'))
        handler = png_handle_zTXt;
    else if (chunk_name == ChunkName('h', 'I', 'S', 'T'))
        handler = png_handle_hIST;
    else if (chunk_name == ChunkName('s', 'C', 'A', 'L'))
        handler = png_handle_sCAL;
    else if (chunk_name == ChunkName('s', 'P', 'L', 'T'))
        handler = png_handle_sPLT;
    else if (chunk_name == ChunkName('t', 'I', 'M', 'E'))
        handler = png_handle_tIME;
    else if (chunk_name == ChunkName('t', 'R', 'N', 'S'))
        handler = png_handle_tRNS;
    else if (chunk_name == ChunkName('b', 'K', 'G', 'D'))
        handler = png_handle_bKGD;
    else if (chunk_name == ChunkName('i', 'T', 'X', 't'))
        handler = png_handle_iTXt;

    if (need_more()) {
        png_push_save_buffer(png_ptr);
        return;
    }
    if (handler != nullptr)
        handler(png_ptr, info_ptr, png_ptr->chunk_size);
    else
        png_handle_unknown(png_ptr, info_ptr, png_ptr->chunk_size, 0);
    finish_chunk();
}

extern "C" void png_push_read_IDAT(L20PngStruct* png_ptr) {
    if ((png_ptr->mode & kModeHaveChunkHeader) == 0) {
        if (png_ptr->buffer_size <= 7) {
            png_push_save_buffer(png_ptr);
            return;
        }
        unsigned char buf[8];
        png_push_fill_buffer(png_ptr, buf, 4);
        png_ptr->chunk_size = png_get_uint_31(png_ptr, buf);
        png_reset_crc(png_ptr);
        png_crc_read(png_ptr, buf, 4);
        png_ptr->chunk_name = ChunkName(static_cast<char>(buf[0]),
                                        static_cast<char>(buf[1]),
                                        static_cast<char>(buf[2]),
                                        static_cast<char>(buf[3]));
        png_ptr->mode |= kModeHaveChunkHeader;
        if (png_ptr->chunk_name != ChunkName('I', 'D', 'A', 'T')) {
            png_ptr->process_mode = 1;
            if ((png_ptr->flags & kFlagZstreamEnded) == 0)
                png_error(png_ptr, "Not enough compressed data");
            return;
        }
        png_ptr->idat_size = png_ptr->chunk_size;
    }

    if (png_ptr->idat_size != 0) {
        if (png_ptr->save_buffer_size != 0) {
            std::size_t n = png_ptr->save_buffer_size > png_ptr->idat_size
                                ? png_ptr->idat_size
                                : png_ptr->save_buffer_size;
            png_calculate_crc(png_ptr, png_ptr->save_buffer_ptr, n);
            png_process_IDAT_data(png_ptr, png_ptr->save_buffer_ptr, n);
            png_ptr->idat_size -= static_cast<uint32>(n);
            png_ptr->buffer_size -= n;
            png_ptr->save_buffer_size -= n;
            png_ptr->save_buffer_ptr += n;
        }
        if (png_ptr->idat_size != 0 &&
            png_ptr->current_buffer_size != 0) {
            std::size_t n =
                png_ptr->current_buffer_size > png_ptr->idat_size
                    ? png_ptr->idat_size
                    : png_ptr->current_buffer_size;
            png_calculate_crc(png_ptr, png_ptr->buffer, n);
            png_process_IDAT_data(png_ptr, png_ptr->buffer, n);
            png_ptr->idat_size -= static_cast<uint32>(n);
            png_ptr->buffer_size -= n;
            png_ptr->current_buffer_size -= n;
            png_ptr->buffer += n;
        }
        if (png_ptr->idat_size != 0)
            return;
    }

    if (png_ptr->buffer_size <= 3) {
        png_push_save_buffer(png_ptr);
        return;
    }
    png_crc_finish(png_ptr, 0);
    png_ptr->field_170 = 0;
    png_ptr->mode = (png_ptr->mode & ~(kModeHaveChunkHeader | kModeHaveIDAT)) |
                    kModeHaveIDAT;
}

extern "C" void png_process_IDAT_data(L20PngStruct* png_ptr,
                                      unsigned char* buffer,
                                      std::size_t buffer_length) {
    if (buffer == nullptr || buffer_length == 0)
        png_error(png_ptr, "No IDAT data (internal error)");
    png_ptr->zstream.next_in = buffer;
    // avail_in 32-bit: panjang kelipatan 2^32 jadi 0 dan langsung
    // kembali (quirk TERAMATI).
    png_ptr->zstream.avail_in = static_cast<uint32>(buffer_length);
    if (png_ptr->zstream.avail_in == 0)
        return;

    for (;;) {
        if ((png_ptr->flags & kFlagZstreamEnded) != 0) {
            png_warning(png_ptr, "Extra compression data in IDAT");
            return;
        }
        if (png_ptr->zstream.avail_out == 0) {
            png_ptr->zstream.avail_out = static_cast<uint32>(
                RowBytesFor(png_ptr->width, png_ptr->pixel_depth) + 1);
            png_ptr->zstream.next_out = png_ptr->row_buf;
        }
        int ret = inflate(&png_ptr->zstream, 2); // Z_SYNC_FLUSH (INFERENSI)
        if (static_cast<uint32>(ret) >= 2) {
            png_ptr->field_170 = 0;
            png_ptr->flags |= kFlagZstreamEnded;
            if (png_ptr->row_number < png_ptr->num_rows &&
                png_ptr->pass < 7) {
                if (ret == -3) {
                    png_benign_error(png_ptr,
                                     "IDAT: ADLER32 checksum mismatch");
                    return;
                }
                png_error(png_ptr, "Decompression error in IDAT");
            }
            png_warning(png_ptr, "Truncated compressed data in IDAT");
            return;
        }
        if (png_ptr->zstream.next_out != png_ptr->row_buf) {
            if (png_ptr->row_number >= png_ptr->num_rows ||
                png_ptr->pass >= 7) {
                png_warning(png_ptr, "Extra compressed data in IDAT");
                png_ptr->field_170 = 0;
                png_ptr->flags |= kFlagZstreamEnded;
                return;
            }
            if (png_ptr->zstream.avail_out == 0)
                png_push_process_row(png_ptr);
        }
        if (ret == 1)
            png_ptr->flags |= kFlagZstreamEnded;
        if (png_ptr->zstream.avail_in == 0)
            return;
    }
}

extern "C" void png_read_push_finish_row(L20PngStruct* png_ptr) {
    // Tabel Adam7 TERAMATI di binary (0x715dd0..).
    static const uint8 kPassStart[7] = {0, 4, 0, 2, 0, 1, 0};
    static const uint8 kPassInc[7] = {8, 8, 4, 4, 2, 2, 1};
    static const uint8 kPassYStart[7] = {0, 0, 4, 0, 2, 0, 1};
    static const uint8 kPassYInc[7] = {8, 8, 8, 4, 4, 2, 2};

    if (++png_ptr->row_number < png_ptr->num_rows)
        return;
    if (png_ptr->interlaced == 0)
        return;
    std::memset(png_ptr->prev_row, 0, png_ptr->rowbytes + 1);
    png_ptr->row_number = 0;

    int pass = png_ptr->pass;
    for (;;) {
        if (pass == 4) {
            pass = png_ptr->width > 1 ? 5 : pass + 2;
        } else if (pass == 2) {
            pass = png_ptr->width < 3 ? pass + 2 : 3;
        } else if (pass == 0) {
            if (png_ptr->width < 5)
                pass += 2;
            else
                pass += 1;
        } else {
            pass += 1;
            if (pass >= 8) {
                png_ptr->pass = static_cast<uint8>(pass);
                return;
            }
            if (pass == 7) {
                png_ptr->pass = 7;
                return;
            }
        }
        uint32 x_num = png_ptr->width + kPassInc[pass] - 1 -
                       kPassStart[pass];
        png_ptr->iwidth = x_num / kPassInc[pass];
        if ((png_ptr->transformations & kTransInterlace) != 0) {
            png_ptr->pass = static_cast<uint8>(pass);
            return;
        }
        uint32 y_num = png_ptr->height + kPassYInc[pass] - 1 -
                       kPassYStart[pass];
        png_ptr->num_rows = y_num / kPassYInc[pass];
        if (x_num >= kPassInc[pass] && y_num >= kPassYInc[pass]) {
            png_ptr->pass = static_cast<uint8>(pass);
            return;
        }
        // Pass kosong: ulangi dengan pass yang sama sebagai titik awal
        // (TERAMATI loop kembali ke pemeriksaan pass).
    }
}

extern "C" void png_push_process_row(L20PngStruct* png_ptr) {
    L20PngRowInfo row_info;
    row_info.width = png_ptr->iwidth;
    row_info.rowbytes =
        RowBytesFor(png_ptr->iwidth, png_ptr->pixel_depth);
    row_info.color_type = png_ptr->color_type;
    row_info.bit_depth = png_ptr->bit_depth;
    row_info.channels = png_ptr->channels;
    row_info.pixel_depth = png_ptr->pixel_depth;

    int filter = png_ptr->row_buf[0];
    if (filter > 4)
        png_error(png_ptr, "bad adaptive filter value");
    if (filter != 0)
        png_read_filter_row(png_ptr, &row_info, png_ptr->row_buf + 1,
                            png_ptr->prev_row + 1, filter);
    std::memcpy(png_ptr->prev_row, png_ptr->row_buf,
                row_info.rowbytes + 1);
    if (png_ptr->transformations != 0)
        png_do_read_transformations(png_ptr, &row_info);

    if (png_ptr->transformed_pixel_depth != 0) {
        if (png_ptr->transformed_pixel_depth != row_info.pixel_depth)
            png_error(png_ptr,
                      "internal progressive row size calculation error");
    } else {
        // Disimpan SEBELUM cek overflow (quirk TERAMATI).
        png_ptr->transformed_pixel_depth = row_info.pixel_depth;
        if (row_info.pixel_depth > png_ptr->max_pixel_depth)
            png_error(png_ptr, "progressive row overflow");
    }

    auto have_row = [&](unsigned char* row, int pass_arg) {
        if (png_ptr->row_fn != nullptr)
            png_ptr->row_fn(png_ptr, row, png_ptr->row_number, pass_arg);
    };
    auto have_and_finish = [&](unsigned char* row, int pass_arg) {
        have_row(row, pass_arg);
        png_read_push_finish_row(png_ptr);
    };
    unsigned char* row = png_ptr->row_buf + 1;

    if (png_ptr->interlaced == 0 ||
        (png_ptr->transformations & kTransInterlace) == 0) {
        have_and_finish(row, png_ptr->pass);
        return;
    }

    int pass = png_ptr->pass;
    if (pass <= 5)
        png_do_read_interlace(&row_info, row, pass);

    // Switch interlace persis disassembly: tiap case memanggil row_fn
    // (row asli / NULL) + finish_row berulang selama pass belum berubah,
    // lalu pemeriksaan pass lanjutan yang TERAMATI per case.
    switch (pass) {
    case 0: {
        for (int i = 0; i < 8; i++) {
            have_and_finish(row, 0);
            if (png_ptr->pass != 0)
                break;
        }
        if (png_ptr->pass == 2) {
            for (int i = 0; i < 4 && png_ptr->pass == 2; i++)
                have_and_finish(nullptr, 2);
        }
        if (png_ptr->pass == 4 && png_ptr->height <= 4) {
            for (int i = 0; i < 2 && png_ptr->pass == 4; i++)
                have_and_finish(nullptr, 4);
        }
        if (png_ptr->pass == 6 && png_ptr->height <= 4)
            have_and_finish(nullptr, 6);
        return;
    }
    case 1: {
        for (int i = 0; i < 8; i++) {
            have_and_finish(row, 1);
            if (png_ptr->pass != 1)
                break;
        }
        if (png_ptr->pass == 2) {
            for (int i = 0; i < 4 && png_ptr->pass == 2; i++)
                have_and_finish(nullptr, 2);
        }
        return;
    }
    case 2: {
        for (int i = 0; i < 4 && png_ptr->pass == 2; i++)
            have_and_finish(row, 2);
        if (png_ptr->pass == 2) {
            for (int i = 0; i < 4; i++) {
                have_and_finish(nullptr, 2);
                if (png_ptr->pass != 2)
                    break;
            }
        }
        if (png_ptr->pass == 4) {
            for (int i = 0; i < 2 && png_ptr->pass == 4; i++)
                have_and_finish(nullptr, 4);
        }
        return;
    }
    case 3: {
        for (int i = 0; i < 4; i++) {
            have_and_finish(row, 3);
            if (png_ptr->pass != 3)
                break;
        }
        if (png_ptr->pass == 4) {
            for (int i = 0; i < 2 && png_ptr->pass == 4; i++)
                have_and_finish(nullptr, 4);
        }
        return;
    }
    case 4: {
        for (int i = 0; i < 2 && png_ptr->pass == 4; i++)
            have_and_finish(row, 4);
        if (png_ptr->pass == 4) {
            for (int i = 0; i < 2; i++) {
                have_and_finish(nullptr, 4);
                if (png_ptr->pass != 4)
                    break;
            }
        }
        if (png_ptr->pass == 6)
            have_and_finish(nullptr, 6);
        return;
    }
    case 5: {
        for (int i = 0; i < 2; i++) {
            have_and_finish(row, 5);
            if (png_ptr->pass != 5)
                break;
        }
        if (png_ptr->pass == 6)
            have_and_finish(nullptr, 6);
        return;
    }
    default: {
        have_and_finish(row, pass);
        if (png_ptr->pass == 6)
            have_and_finish(nullptr, 6);
        return;
    }
    }
}

extern "C" void png_progressive_combine_row(L20PngStruct* png_ptr,
                                            unsigned char* old_row,
                                            unsigned char* new_row) {
    if (png_ptr != nullptr && new_row != nullptr)
        png_combine_row(png_ptr, old_row, new_row, 1);
}

extern "C" void png_set_progressive_read_fn(L20PngStruct* png_ptr,
                                            void* progressive_ptr,
                                            L20PngInfoFn info_fn,
                                            L20PngRowFn row_fn,
                                            L20PngInfoFn end_fn) {
    if (png_ptr == nullptr)
        return;
    png_ptr->info_fn = info_fn;
    png_ptr->row_fn = row_fn;
    png_ptr->end_fn = end_fn;
    png_set_read_fn(png_ptr, progressive_ptr, png_push_fill_buffer);
}

extern "C" void* png_get_progressive_ptr(L20PngStruct* png_ptr) {
    if (png_ptr == nullptr)
        return nullptr;
    // Mengembalikan io_ptr (0x140), bukan field terpisah (TERAMATI).
    return png_ptr->io_ptr;
}

// ================= pngrio.c =================

extern "C" void png_read_data(L20PngStruct* png_ptr, unsigned char* data,
                              std::size_t length) {
    if (png_ptr->read_data_fn != nullptr)
        png_ptr->read_data_fn(png_ptr, data, length);
    else
        png_error(png_ptr, "Call to NULL read function");
}

extern "C" void png_default_read_data(L20PngStruct* png_ptr,
                                      unsigned char* data,
                                      std::size_t length) {
    if (png_ptr == nullptr)
        return;
    if (std::fread(data, 1, length,
                   static_cast<std::FILE*>(png_ptr->io_ptr)) != length)
        png_error(png_ptr, "Read Error");
}

extern "C" void png_set_read_fn(L20PngStruct* png_ptr, void* io_ptr,
                                L20PngRwFn read_data_fn) {
    if (png_ptr == nullptr)
        return;
    png_ptr->read_data_fn =
        read_data_fn != nullptr ? read_data_fn : png_default_read_data;
    png_ptr->io_ptr = io_ptr;
    if (png_ptr->write_data_fn != nullptr) {
        png_ptr->write_data_fn = nullptr;
        png_warning(png_ptr,
                    "Can't set both read_data_fn and write_data_fn in "
                    "the same structure");
    }
    png_ptr->output_flush_fn = nullptr;
}

// ================= pngwio.c =================

extern "C" void png_write_data(L20PngStruct* png_ptr, unsigned char* data,
                               std::size_t length) {
    if (png_ptr->write_data_fn != nullptr)
        png_ptr->write_data_fn(png_ptr, data, length);
    else
        png_error(png_ptr, "Call to NULL write function");
}

extern "C" void png_default_write_data(L20PngStruct* png_ptr,
                                       unsigned char* data,
                                       std::size_t length) {
    if (png_ptr == nullptr)
        return;
    if (std::fwrite(data, 1, length,
                    static_cast<std::FILE*>(png_ptr->io_ptr)) != length)
        png_error(png_ptr, "Write Error");
}

extern "C" void png_flush(L20PngStruct* png_ptr) {
    if (png_ptr->output_flush_fn != nullptr)
        png_ptr->output_flush_fn(png_ptr);
}

extern "C" void png_default_flush(L20PngStruct* png_ptr) {
    if (png_ptr == nullptr)
        return;
    std::fflush(static_cast<std::FILE*>(png_ptr->io_ptr));
}

extern "C" void png_set_write_fn(L20PngStruct* png_ptr, void* io_ptr,
                                 L20PngRwFn write_data_fn,
                                 L20PngFlushFn output_flush_fn) {
    if (png_ptr == nullptr)
        return;
    png_ptr->io_ptr = io_ptr;
    png_ptr->write_data_fn =
        write_data_fn != nullptr ? write_data_fn : png_default_write_data;
    png_ptr->output_flush_fn =
        output_flush_fn != nullptr ? output_flush_fn : png_default_flush;
    if (png_ptr->read_data_fn != nullptr) {
        png_ptr->read_data_fn = nullptr;
        png_warning(png_ptr,
                    "Can't set both read_data_fn and write_data_fn in "
                    "the same structure");
    }
}

// ================= pngwtran.c =================

namespace {

// PNG_PACK inline (TERAMATI): hanya bit_depth baris 8, 1 channel,
// dikemas ke bit_depth png_ptr 1/2/4.
void DoPack(L20PngStruct* png_ptr, L20PngRowInfo* row_info,
            unsigned char* row) {
    uint8 bit_depth = png_ptr->bit_depth;
    uint32 width = row_info->width;
    if (bit_depth == 1) {
        unsigned char* sp = row;
        unsigned char* dp = row;
        int shift = 7;
        unsigned char v = 0;
        for (uint32 i = 0; i < width; i++) {
            if (*sp++ != 0)
                v = static_cast<unsigned char>(v | (1 << shift));
            if (shift == 0) {
                *dp++ = v;
                shift = 7;
                v = 0;
            } else {
                shift--;
            }
        }
        if (shift != 7)
            *dp = v;
    } else if (bit_depth == 2 || bit_depth == 4) {
        int mask = bit_depth == 2 ? 0x03 : 0x0f;
        int shift = bit_depth == 2 ? 6 : 4;
        unsigned char* sp = row;
        unsigned char* dp = row;
        unsigned char v = 0;
        for (uint32 i = 0; i < width; i++) {
            v = static_cast<unsigned char>(
                v | ((*sp++ & mask) << shift));
            if (shift == 0) {
                *dp++ = v;
                shift = bit_depth == 2 ? 6 : 4;
                v = 0;
            } else {
                shift -= bit_depth;
            }
        }
        if (shift != (bit_depth == 2 ? 6 : 4))
            *dp = v;
    }
    row_info->bit_depth = bit_depth;
    row_info->pixel_depth =
        static_cast<uint8>(row_info->channels * bit_depth);
    row_info->rowbytes = RowBytesFor(row_info->width, row_info->pixel_depth);
}

// PNG_SHIFT inline (TERAMATI), termasuk mask replikasi sub-byte.
void DoShift(L20PngStruct* png_ptr, L20PngRowInfo* row_info,
             unsigned char* row) {
    int shift[4] = {0, 0, 0, 0};
    int channels = 0;
    if ((row_info->color_type & 2) != 0) {
        shift[channels++] = png_ptr->sig_bit_red;
        shift[channels++] = png_ptr->sig_bit_green;
        shift[channels++] = png_ptr->sig_bit_blue;
    } else {
        shift[channels++] = png_ptr->sig_bit_gray;
    }
    if ((row_info->color_type & 4) != 0)
        shift[channels++] = png_ptr->sig_bit_alpha;

    int bit_depth = row_info->bit_depth;
    int unshift[4];
    for (int i = 0; i < channels; i++)
        unshift[i] = bit_depth - shift[i];

    if (bit_depth < 8) {
        int mask = 0xff;
        if (bit_depth == 2 && png_ptr->sig_bit_gray == 1)
            mask = 0x55;
        else if (bit_depth == 4 && png_ptr->sig_bit_gray == 3)
            mask = 0x11;
        for (std::size_t i = 0; i < row_info->rowbytes; i++) {
            int v = 0;
            for (int s = unshift[0]; s > -shift[0]; s -= shift[0]) {
                if (s >= 1)
                    v |= row[i] << s;
                else
                    v |= (row[i] >> (-s)) & mask;
            }
            row[i] = static_cast<unsigned char>(v);
        }
    } else if (bit_depth == 8) {
        std::size_t total =
            static_cast<std::size_t>(row_info->width) * channels;
        for (std::size_t i = 0; i < total; i++) {
            int c = static_cast<int>(i % static_cast<std::size_t>(channels));
            int v = 0;
            for (int s = unshift[c]; s > -shift[c]; s -= shift[c]) {
                if (s > 0)
                    v |= row[i] << s;
                else
                    v |= row[i] >> (-s);
            }
            row[i] = static_cast<unsigned char>(v);
        }
    } else {
        std::size_t total =
            static_cast<std::size_t>(row_info->width) * channels;
        for (std::size_t i = 0; i < total; i++) {
            int c = static_cast<int>(i % static_cast<std::size_t>(channels));
            int sample = (row[2 * i] << 8) | row[2 * i + 1];
            int v = 0;
            for (int s = unshift[c]; s > -shift[c]; s -= shift[c]) {
                if (s > 0)
                    v |= sample << s;
                else
                    v |= sample >> (-s);
            }
            row[2 * i] = static_cast<unsigned char>(v >> 8);
            row[2 * i + 1] = static_cast<unsigned char>(v);
        }
    }
}

// PNG_SWAP_ALPHA inline (TERAMATI): color_type 4 (gray+alpha) tukar
// pasangan channel; 6 (RGBA) tukar R<->B? Urutan byte hasil TERAMATI:
// 8-bit RGBA [r,g,b,a] -> [g,b,a,r]?? Lihat catatan di pemanggil.
void DoSwapAlpha(L20PngRowInfo* row_info, unsigned char* row) {
    uint32 width = row_info->width;
    if (row_info->color_type == 4) {
        if (row_info->bit_depth == 8) {
            for (uint32 i = 0; i < width; i++) {
                unsigned char t = row[2 * i];
                row[2 * i] = row[2 * i + 1];
                row[2 * i + 1] = t;
            }
        } else {
            for (uint32 i = 0; i < width; i++) {
                unsigned char t0 = row[4 * i];
                unsigned char t1 = row[4 * i + 1];
                row[4 * i] = row[4 * i + 2];
                row[4 * i + 1] = row[4 * i + 3];
                row[4 * i + 2] = t0;
                row[4 * i + 3] = t1;
            }
        }
    } else if (row_info->color_type == 6) {
        if (row_info->bit_depth == 8) {
            for (uint32 i = 0; i < width; i++) {
                unsigned char r = row[4 * i];
                row[4 * i] = row[4 * i + 1];
                row[4 * i + 1] = row[4 * i + 2];
                row[4 * i + 2] = row[4 * i + 3];
                row[4 * i + 3] = r;
            }
        } else {
            for (uint32 i = 0; i < width; i++) {
                unsigned char t0 = row[8 * i];
                unsigned char t1 = row[8 * i + 1];
                row[8 * i] = row[8 * i + 2];
                row[8 * i + 1] = row[8 * i + 3];
                row[8 * i + 2] = row[8 * i + 4];
                row[8 * i + 3] = row[8 * i + 5];
                row[8 * i + 4] = row[8 * i + 6];
                row[8 * i + 5] = row[8 * i + 7];
                row[8 * i + 6] = t0;
                row[8 * i + 7] = t1;
            }
        }
    }
}

// PNG_INVERT_ALPHA inline (TERAMATI): komplemen byte alpha saja.
void DoInvertAlpha(L20PngRowInfo* row_info, unsigned char* row) {
    uint32 width = row_info->width;
    if (row_info->color_type == 4) {
        if (row_info->bit_depth == 8) {
            for (uint32 i = 0; i < width; i++)
                row[2 * i + 1] =
                    static_cast<unsigned char>(~row[2 * i + 1]);
        } else {
            for (uint32 i = 0; i < width; i++) {
                row[4 * i + 2] =
                    static_cast<unsigned char>(~row[4 * i + 2]);
                row[4 * i + 3] =
                    static_cast<unsigned char>(~row[4 * i + 3]);
            }
        }
    } else if (row_info->color_type == 6) {
        if (row_info->bit_depth == 8) {
            for (uint32 i = 0; i < width; i++)
                row[4 * i + 3] =
                    static_cast<unsigned char>(~row[4 * i + 3]);
        } else {
            for (uint32 i = 0; i < width; i++) {
                row[8 * i + 6] =
                    static_cast<unsigned char>(~row[8 * i + 6]);
                row[8 * i + 7] =
                    static_cast<unsigned char>(~row[8 * i + 7]);
            }
        }
    }
}

} // namespace

extern "C" void png_do_write_transformations(L20PngStruct* png_ptr,
                                             L20PngRowInfo* row_info) {
    if (png_ptr == nullptr)
        return;
    unsigned char* row = png_ptr->row_buf + 1;

    if ((png_ptr->transformations & kTransUserTransform) != 0 &&
        png_ptr->write_user_transform_fn != nullptr)
        png_ptr->write_user_transform_fn(png_ptr, row_info, row);

    if ((png_ptr->transformations & kTransStripAlpha) != 0)
        // at_start = 1 & ~(flags >> 7) (TERAMATI bic).
        png_do_strip_channel(row_info, row,
                             1 & ~static_cast<int>(png_ptr->flags >> 7));

    if ((png_ptr->transformations & kTransPackswap) != 0)
        png_do_packswap(row_info, row);

    if ((png_ptr->transformations & kTransPack) != 0 &&
        row_info->bit_depth == 8 && row_info->channels == 1)
        DoPack(png_ptr, row_info, row);

    if ((png_ptr->transformations & kTransSwap) != 0)
        png_do_swap(row_info, row);

    if ((png_ptr->transformations & kTransShift) != 0 &&
        row_info->color_type != 3)
        DoShift(png_ptr, row_info, row);

    // Urutan TERAMATI: swap-alpha inline, invert-alpha inline,
    // baru png_do_bgr dan png_do_invert (eksternal).
    // Catatan swap-alpha RGBA: rotasi [r,g,b,a]->[g,b,a,r] persis
    // disassembly (bukan tukar r/b biasa) — quirk dipertahankan.
    if ((png_ptr->transformations & kTransSwapAlpha) != 0)
        DoSwapAlpha(row_info, row);

    if ((png_ptr->transformations & kTransInvertAlpha) != 0)
        DoInvertAlpha(row_info, row);

    if ((png_ptr->transformations & kTransBGR) != 0)
        png_do_bgr(row_info, row);

    if ((png_ptr->transformations & kTransInvertMono) != 0)
        png_do_invert(row_info, row);
}
