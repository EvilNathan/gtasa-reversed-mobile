// L14_libpng: pngrutil.c, 50 functions. See L14PngRutil.h for provenance.
// Behaviour follows the disassembly of libGTASA.so (ab39a4ce...), including
// quirks noted inline. Status: reversed (not verified).

#include "L14PngRutil.h"

#include <cstring>

namespace {

// png_error/png_chunk_error longjmp in the original (INFERENSI from every
// call site falling through to code that assumes they do not return).
// Callers below still `return` after them so host stubs that return stay
// safe; that extra return is unreachable in the original.

bool ensure_read_buffer(L14PngStruct* png_ptr, std::size_t size) {
    if (png_ptr->read_buffer_size < size) {
        if (png_ptr->read_buffer != nullptr) {
            png_free(png_ptr, png_ptr->read_buffer);
            png_ptr->read_buffer = nullptr;
            png_ptr->read_buffer_size = 0;
        }
        auto* buf = static_cast<uint8*>(png_malloc_base(png_ptr, size));
        if (buf == nullptr)
            return false;
        std::memset(buf, 0, size);
        png_ptr->read_buffer = buf;
        png_ptr->read_buffer_size = size;
    }
    return true;
}

// Returns false when the caller must stop (missing IHDR already reported).
bool check_ihdr(L14PngStruct* png_ptr) {
    if ((png_ptr->mode & 1) == 0) {
        png_chunk_error(png_ptr, "missing IHDR");
        return false;
    }
    return true;
}

// mode bit 2 = PLTE seen, bit 4 = IDAT seen. Returns false when out of place.
bool check_not_after_plte_idat(L14PngStruct* png_ptr, uint32 length) {
    if ((png_ptr->mode & 6) != 0) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "out of place");
        return false;
    }
    return true;
}

bool check_not_after_idat(L14PngStruct* png_ptr, uint32 length) {
    if ((png_ptr->mode & 4) != 0) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "out of place");
        return false;
    }
    return true;
}

// Chunk-cache gate (sPLT/tEXt/zTXt/iTXt). 0 = proceed, 1 = skip silently,
// 2 = skip, cache just filled (caller reports "no space in chunk cache").
int chunk_cache_gate(L14PngStruct* png_ptr, uint32 length) {
    uint32 cache = png_ptr->user_chunk_cache_max;
    if (cache == 1) {
        png_crc_finish(png_ptr, length);
        return 1;
    }
    if (cache > 1) {
        --cache;
        png_ptr->user_chunk_cache_max = cache;
        if (cache == 1) {
            png_crc_finish(png_ptr, length);
            return 2;
        }
    }
    return 0;
}

int32 get_fixed_point(const uint8* buf) {
    // TERAMATI (gAMA/cHRM inline): negative BE32 becomes -1.
    const uint32 u = png_get_uint_32(buf);
    return (u & 0x80000000u) != 0 ? -1 : static_cast<int32>(u);
}

uint32 make_chunk_name(const char* name) {
    return (static_cast<uint32>(static_cast<uint8>(name[0])) << 24) |
           (static_cast<uint32>(static_cast<uint8>(name[1])) << 16) |
           (static_cast<uint32>(static_cast<uint8>(name[2])) << 8) |
           static_cast<uint32>(static_cast<uint8>(name[3]));
}

} // namespace

extern "C" {

// ---------------------------------------------------------------------------
// Integer readers
// ---------------------------------------------------------------------------

uint32 png_get_uint_31(L14PngStruct* png_ptr, const uint8* buf) {
    const uint32 uval = png_get_uint_32(buf);
    if ((uval & 0x80000000u) != 0)
        png_error(png_ptr, "PNG unsigned integer out of range");
    return uval;
}

uint32 png_get_uint_32(const uint8* buf) {
    return (static_cast<uint32>(buf[0]) << 24) |
           (static_cast<uint32>(buf[1]) << 16) |
           (static_cast<uint32>(buf[2]) << 8) |
           static_cast<uint32>(buf[3]);
}

int32 png_get_int_32(const uint8* buf) {
    // TERAMATI quirk: sign-magnitude style decode, so 0x80000000 -> 0 and
    // 0xffffffff -> -1 (not two's complement).
    const uint32 uval = png_get_uint_32(buf);
    if ((uval & 0x80000000u) == 0)
        return static_cast<int32>(uval);
    return -static_cast<int32>((~uval + 1u) & 0x7fffffffu);
}

uint16 png_get_uint_16(const uint8* buf) {
    return static_cast<uint16>((static_cast<uint32>(buf[0]) << 8) |
                               static_cast<uint32>(buf[1]));
}

// ---------------------------------------------------------------------------
// Signature / chunk header / chunk checks
// ---------------------------------------------------------------------------

void png_read_sig(L14PngStruct* png_ptr, L14PngInfo* info_ptr) {
    if (png_ptr->sig_bytes > 7)
        return;
    const std::size_t num_to_check = 8u - png_ptr->sig_bytes;
    const std::size_t sig_read = png_ptr->sig_bytes;
    png_ptr->io_state = 0x11;
    png_read_data(png_ptr, info_ptr->signature + sig_read, num_to_check);
    const int ret = png_sig_cmp(info_ptr->signature, sig_read, num_to_check);
    png_ptr->sig_bytes = 8;
    if (ret != 0) {
        if (sig_read <= 3 &&
            png_sig_cmp(info_ptr->signature, sig_read, num_to_check - 4) != 0)
            png_error(png_ptr, "Not a PNG file");
        else
            png_error(png_ptr, "PNG file corrupted by ASCII conversion");
        return;
    }
    if (sig_read <= 2)
        png_ptr->mode |= 0x1000;
}

uint32 png_read_chunk_header(L14PngStruct* png_ptr) {
    uint8 buf[8];
    png_ptr->io_state = 0x21;
    png_read_data(png_ptr, buf, 8);
    const uint32 length = png_get_uint_31(png_ptr, buf);
    png_ptr->chunk_name = png_get_uint_32(buf + 4);
    png_reset_crc(png_ptr);
    png_calculate_crc(png_ptr, buf + 4, 4);
    png_check_chunk_name(png_ptr, png_ptr->chunk_name);
    png_check_chunk_length(png_ptr, length);
    png_ptr->io_state = 0x41;
    return length;
}

void png_check_chunk_name(L14PngStruct* png_ptr, uint32 chunk_name) {
    for (int i = 0; i < 4; ++i) {
        const uint32 c = (chunk_name >> (i * 8)) & 0xffu;
        const bool letter = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        if (!letter) {
            png_chunk_error(png_ptr, "invalid chunk type");
            return;
        }
    }
}

void png_check_chunk_length(L14PngStruct* png_ptr, uint32 length) {
    std::size_t limit = png_ptr->user_chunk_malloc_max;
    if (limit - 1 > 0x7ffffffeu)
        limit = 0x7fffffffu;
    if (png_ptr->chunk_name == make_chunk_name("IDAT")) {
        const std::size_t row =
            static_cast<std::size_t>(png_ptr->width) * png_ptr->channels *
                (png_ptr->bit_depth > 8 ? 2u : 1u) +
            (png_ptr->interlaced != 0 ? 6u : 0u) + 1u;
        std::size_t total;
        if (row == 0 || 0xffffffffu / row < png_ptr->height)
            total = 0x7fffffffu;
        else
            total = row * png_ptr->height;
        const std::size_t denom = row < 0x7f36u ? row : 0x7f36u;
        std::size_t est = (denom == 0 ? total : total / denom * 5) + total + 11;
        if (est > 0x7fffffffu)
            est = 0x7fffffffu;
        if (est < limit)
            limit = est;
    }
    if (limit < length)
        png_chunk_error(png_ptr, "chunk data is too large");
}

// ---------------------------------------------------------------------------
// CRC
// ---------------------------------------------------------------------------

void png_crc_read(L14PngStruct* png_ptr, uint8* buf, uint32 length) {
    if (png_ptr != nullptr) {
        png_read_data(png_ptr, buf, length);
        png_calculate_crc(png_ptr, buf, length);
    }
}

int png_crc_error(L14PngStruct* png_ptr) {
    uint8 crc_bytes[4];
    png_ptr->io_state = 0x81;
    png_read_data(png_ptr, crc_bytes, 4);
    const bool ancillary = ((png_ptr->chunk_name >> 24) & 0x20u) != 0;
    bool need_crc;
    if (ancillary)
        need_crc = (png_ptr->flags & 0x300u) != 0x300u;
    else
        need_crc = (png_ptr->flags & 0x800u) == 0;
    if (!need_crc)
        return 0;
    return png_get_uint_32(crc_bytes) != png_ptr->crc ? 1 : 0;
}

int png_crc_finish(L14PngStruct* png_ptr, uint32 skip) {
    uint8 buf[1024];
    while (skip > 0) {
        const uint32 chunk = skip > 1024 ? 1024 : skip;
        // TERAMATI: crc_read is inlined here and the loop runs even for a
        // NULL png_ptr (only the actual read is skipped).
        if (png_ptr != nullptr) {
            png_read_data(png_ptr, buf, chunk);
            png_calculate_crc(png_ptr, buf, chunk);
        }
        skip -= chunk;
    }
    if (png_ptr == nullptr)
        return 0;
    if (png_crc_error(png_ptr) == 0)
        return 0;
    const bool ancillary = ((png_ptr->chunk_name >> 24) & 0x20u) != 0;
    if (ancillary && (png_ptr->flags & 0x200u) == 0) {
        png_chunk_warning(png_ptr, "CRC error");
        return 1;
    }
    if (!ancillary && (png_ptr->flags & 0x400u) != 0) {
        png_chunk_warning(png_ptr, "CRC error");
        return 1;
    }
    png_chunk_error(png_ptr, "CRC error");
    return 1;
}

// ---------------------------------------------------------------------------
// IHDR / PLTE / IEND
// ---------------------------------------------------------------------------

void png_handle_IHDR(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if ((png_ptr->mode & 1) != 0) {
        png_chunk_error(png_ptr, "out of place");
        return;
    }
    if (length != 13) {
        png_chunk_error(png_ptr, "invalid");
        return;
    }
    png_ptr->mode |= 1;
    uint8 buf[13];
    png_crc_read(png_ptr, buf, 13);
    png_crc_finish(png_ptr, 0);
    png_ptr->width = png_get_uint_31(png_ptr, buf);
    png_ptr->height = png_get_uint_31(png_ptr, buf + 4);
    png_ptr->bit_depth = buf[8];
    png_ptr->color_type = buf[9];
    png_ptr->compression_type = buf[10];
    png_ptr->filter_type = buf[11];
    png_ptr->interlaced = buf[12];
    static const uint8 channels_table[5] = {3, 1, 2, 1, 4}; // color 2..6
    const unsigned color = png_ptr->color_type;
    png_ptr->channels =
        (color >= 2 && color <= 6) ? channels_table[color - 2] : 1;
    png_ptr->pixel_depth =
        static_cast<uint8>(png_ptr->bit_depth * png_ptr->channels);
    if (png_ptr->pixel_depth >= 8)
        png_ptr->rowbytes = static_cast<std::size_t>(png_ptr->width) *
                            (png_ptr->pixel_depth >> 3);
    else
        png_ptr->rowbytes =
            (static_cast<std::size_t>(png_ptr->width) * png_ptr->pixel_depth +
             7) >>
            3;
    png_set_IHDR(png_ptr, info_ptr, png_ptr->width, png_ptr->height,
                 png_ptr->bit_depth, png_ptr->color_type, png_ptr->interlaced,
                 png_ptr->compression_type, png_ptr->filter_type);
}

void png_handle_PLTE(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if ((png_ptr->mode & 2) != 0) {
        // TERAMATI: duplicate PLTE errors without crc_finish first.
        png_chunk_error(png_ptr, "duplicate");
        return;
    }
    if ((png_ptr->mode & 4) != 0) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "out of place");
        return;
    }
    png_ptr->mode |= 2;
    if ((png_ptr->color_type & 2) == 0) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "ignored in grayscale PNG");
        return;
    }
    if (length > 768 || length % 3 != 0) {
        png_crc_finish(png_ptr, length);
        if (png_ptr->color_type == 3)
            png_chunk_error(png_ptr, "invalid");
        else
            png_chunk_benign_error(png_ptr, "invalid");
        return;
    }
    uint32 num = length / 3;
    const uint32 max_num =
        png_ptr->color_type == 3 ? (1u << png_ptr->bit_depth) : 256u;
    if (num > max_num)
        num = max_num;
    L14PngColor palette[256];
    for (uint32 i = 0; i < num; ++i) {
        uint8 rgb[3];
        png_crc_read(png_ptr, rgb, 3);
        palette[i].red = rgb[0];
        palette[i].green = rgb[1];
        palette[i].blue = rgb[2];
    }
    png_crc_finish(png_ptr, length - 3 * num);
    png_set_PLTE(png_ptr, info_ptr, palette, static_cast<int>(num));
    if (png_ptr->num_trans != 0 || (info_ptr->valid & 0x10) != 0) {
        png_ptr->num_trans = 0;
        info_ptr->num_trans = 0;
        png_chunk_benign_error(png_ptr, "tRNS must be after");
    }
    if ((info_ptr->valid & 0x40) != 0)
        png_chunk_benign_error(png_ptr, "hIST must be after");
    if ((info_ptr->valid & 0x20) != 0)
        png_chunk_benign_error(png_ptr, "bKGD must be after");
}

void png_handle_IEND(L14PngStruct* png_ptr, L14PngInfo* /*info_ptr*/,
                     uint32 length) {
    if ((0x5u & ~png_ptr->mode) != 0) {
        png_chunk_error(png_ptr, "out of place");
        return;
    }
    png_ptr->mode |= 0x18;
    png_crc_finish(png_ptr, length);
    if (length != 0)
        png_chunk_benign_error(png_ptr, "invalid");
}

// ---------------------------------------------------------------------------
// gAMA / sBIT / cHRM / sRGB
// ---------------------------------------------------------------------------

void png_handle_gAMA(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if (!check_not_after_plte_idat(png_ptr, length))
        return;
    if (length != 4) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "invalid");
        return;
    }
    uint8 buf[4];
    png_crc_read(png_ptr, buf, 4);
    if (png_crc_finish(png_ptr, 0) != 0)
        return;
    png_colorspace_set_gamma(png_ptr, &png_ptr->colorspace,
                             get_fixed_point(buf));
    png_colorspace_sync(png_ptr, info_ptr);
}

void png_handle_sBIT(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if (!check_not_after_plte_idat(png_ptr, length))
        return;
    if ((info_ptr->valid & 2) != 0) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "duplicate");
        return;
    }
    const uint32 true_length =
        png_ptr->color_type == 3 ? 3u : png_ptr->channels;
    const uint32 sample_depth =
        png_ptr->color_type == 3 ? 8u : png_ptr->bit_depth;
    if (length > 4 || length != true_length) {
        // TERAMATI: benign error is reported before crc_finish here.
        png_chunk_benign_error(png_ptr, "invalid");
        png_crc_finish(png_ptr, length);
        return;
    }
    uint8 buf[4];
    for (int i = 0; i < 4; ++i)
        buf[i] = static_cast<uint8>(sample_depth);
    png_crc_read(png_ptr, buf, length);
    if (png_crc_finish(png_ptr, 0) != 0)
        return;
    for (uint32 i = 0; i < length; ++i) {
        if (static_cast<uint32>(buf[i] - 1) >= sample_depth) {
            png_chunk_benign_error(png_ptr, "invalid");
            return;
        }
    }
    if ((png_ptr->color_type & 2) != 0) {
        png_ptr->sig_bit.red = buf[0];
        png_ptr->sig_bit.green = buf[1];
        png_ptr->sig_bit.blue = buf[2];
        png_ptr->sig_bit.alpha = buf[3];
    } else {
        png_ptr->sig_bit.gray = buf[0];
        png_ptr->sig_bit.red = buf[0];
        png_ptr->sig_bit.green = buf[0];
        png_ptr->sig_bit.blue = buf[0];
        png_ptr->sig_bit.alpha = buf[1];
    }
    png_set_sBIT(png_ptr, info_ptr, &png_ptr->sig_bit);
}

void png_handle_cHRM(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if (!check_not_after_plte_idat(png_ptr, length))
        return;
    if (length != 32) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "invalid");
        return;
    }
    uint8 buf[32];
    png_crc_read(png_ptr, buf, 32);
    if (png_crc_finish(png_ptr, 0) != 0)
        return;
    // Chunk order white,red,green,blue; struct order red,green,blue,white.
    int32 xy[8];
    xy[6] = get_fixed_point(buf + 0);
    xy[7] = get_fixed_point(buf + 4);
    xy[0] = get_fixed_point(buf + 8);
    xy[1] = get_fixed_point(buf + 12);
    xy[2] = get_fixed_point(buf + 16);
    xy[3] = get_fixed_point(buf + 20);
    xy[4] = get_fixed_point(buf + 24);
    xy[5] = get_fixed_point(buf + 28);
    const bool bad_sign = ((buf[12] | buf[16] | buf[20] | buf[24] | buf[28]) &
                           0x80) != 0;
    if (bad_sign || xy[6] == -1 || xy[7] == -1 || xy[0] == -1) {
        png_chunk_benign_error(png_ptr, "invalid");
        return;
    }
    if ((png_ptr->colorspace.flags & 0x8000) != 0)
        return;
    if ((png_ptr->colorspace.flags & 0x10) != 0) {
        png_ptr->colorspace.flags |= 0x8000;
        png_colorspace_sync(png_ptr, info_ptr);
        png_chunk_benign_error(png_ptr, "duplicate");
        return;
    }
    png_ptr->colorspace.flags |= 0x10;
    png_colorspace_set_chromaticities(png_ptr, &png_ptr->colorspace, xy, 1);
    png_colorspace_sync(png_ptr, info_ptr);
}

void png_handle_sRGB(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if (!check_not_after_plte_idat(png_ptr, length))
        return;
    if (length != 1) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "invalid");
        return;
    }
    uint8 buf[1];
    png_crc_read(png_ptr, buf, 1);
    if (png_crc_finish(png_ptr, 0) != 0)
        return;
    if ((png_ptr->colorspace.flags & 0x8000) != 0)
        return;
    if ((png_ptr->colorspace.flags & 4) != 0) {
        png_ptr->colorspace.flags |= 0x8000;
        png_colorspace_sync(png_ptr, info_ptr);
        png_chunk_benign_error(png_ptr, "too many profiles");
        return;
    }
    png_colorspace_set_sRGB(png_ptr, &png_ptr->colorspace, buf[0]);
    png_colorspace_sync(png_ptr, info_ptr);
}

// ---------------------------------------------------------------------------
// Inflate plumbing (ABI quirks TERAMATI, see header notes in .cpp below)
// ---------------------------------------------------------------------------

int png_inflate_claim(L14PngStruct* png_ptr, uint32 owner) {
    if (png_ptr->zowner != 0) {
        char buffer[64];
        buffer[0] = static_cast<char>(png_ptr->zowner >> 24);
        buffer[1] = static_cast<char>(png_ptr->zowner >> 16);
        buffer[2] = static_cast<char>(png_ptr->zowner >> 8);
        buffer[3] = static_cast<char>(png_ptr->zowner);
        buffer[4] = '\0';
        png_safecat(buffer, sizeof(buffer), 4, " using zstream");
        png_chunk_warning(png_ptr, buffer);
        png_ptr->zowner = 0;
    }
    png_ptr->zstream.next_in = nullptr;
    png_ptr->zstream.avail_in = 0;
    png_ptr->zstream.next_out = nullptr;
    png_ptr->zstream.avail_out = 0;
    int ret;
    if ((png_ptr->flags & 2) == 0) {
        ret = inflateInit_(&png_ptr->zstream, "1.1.3", 0x70);
        if (ret == 0)
            png_ptr->flags |= 2;
    } else {
        ret = inflateReset(&png_ptr->zstream);
    }
    if (ret != 0) {
        png_zstream_error(png_ptr, ret);
        return ret;
    }
    png_ptr->zowner = owner;
    return 0;
}

int png_inflate_read(L14PngStruct* png_ptr, uint8* read_buffer,
                     uint32* chunk_bytes, uint8* next_out,
                     std::size_t* out_size, int finish) {
    // TERAMATI ABI quirk: DWARF lists a read_size parameter, but it is the
    // constant 1024 in the binary; the real ABI is these 6 arguments.
    if (png_ptr->zowner != png_ptr->chunk_name) {
        png_ptr->zstream.msg = const_cast<char*>("zstream unclaimed");
        // TERAMATI: return register is unset on this path in the original.
        return 0;
    }
    const int flush = finish != 0 ? 4 : 2;
    png_ptr->zstream.next_out = next_out;
    png_ptr->zstream.avail_out = 0;
    int ret;
    do {
        if (png_ptr->zstream.avail_in == 0) {
            const uint32 read_size = *chunk_bytes > 1024 ? 1024 : *chunk_bytes;
            png_crc_read(png_ptr, read_buffer, read_size);
            png_ptr->zstream.next_in = read_buffer;
            png_ptr->zstream.avail_in = read_size;
            *chunk_bytes -= read_size;
        }
        if (png_ptr->zstream.avail_out == 0) {
            const std::size_t avail =
                *out_size > 0xffffffffu ? 0xffffffffu : *out_size;
            png_ptr->zstream.avail_out = static_cast<uint32>(avail);
            *out_size -= avail;
        }
        ret = inflate(&png_ptr->zstream, *chunk_bytes == 0 ? flush : 0);
    } while (ret == 0 && (*out_size != 0 || png_ptr->zstream.avail_out != 0));
    *out_size += png_ptr->zstream.avail_out;
    png_ptr->zstream.avail_out = 0;
    return png_zstream_error(png_ptr, ret);
}

int png_inflate(L14PngStruct* png_ptr, uint32 owner, const uint8* input,
                std::size_t* input_size, uint8* output,
                std::size_t* output_size) {
    // TERAMATI ABI quirk: DWARF finish parameter is the constant 1.
    if (png_ptr->zowner != owner) {
        png_ptr->zstream.msg = const_cast<char*>("zstream unclaimed");
        return -2;
    }
    uint8 tmp[1024];
    png_ptr->zstream.next_in = input;
    png_ptr->zstream.avail_in = static_cast<uint32>(
        *input_size > 0xffffffffu ? 0xffffffffu : *input_size);
    std::size_t remaining = *output_size;
    const std::size_t limit = output != nullptr ? 0xffffffffu : 1024u;
    png_ptr->zstream.next_out = output != nullptr ? output : tmp;
    int ret;
    do {
        const std::size_t avail = remaining > limit ? limit : remaining;
        if (output == nullptr)
            png_ptr->zstream.next_out = tmp;
        png_ptr->zstream.avail_out = static_cast<uint32>(avail);
        remaining -= avail;
        ret = inflate(&png_ptr->zstream, remaining == 0 ? 4 : 0);
    } while (ret == 0);
    if (output == nullptr)
        png_ptr->zstream.next_out = nullptr;
    const std::size_t unused = remaining + png_ptr->zstream.avail_out;
    if (unused != 0)
        *output_size -= unused;
    if (png_ptr->zstream.avail_in != 0)
        *input_size -= png_ptr->zstream.avail_in;
    png_zstream_error(png_ptr, ret);
    return ret;
}

int png_decompress_chunk(L14PngStruct* png_ptr, uint32 chunklength,
                         std::size_t prefix_size, std::size_t* newlength) {
    // TERAMATI ABI quirk: DWARF terminate parameter is the constant 1.
    std::size_t limit = png_ptr->user_chunk_malloc_max;
    if (limit + 1 <= 1)
        limit = static_cast<std::size_t>(-1);
    if (limit < prefix_size + 1) {
        png_zstream_error(png_ptr, -4);
        return -4;
    }
    limit -= prefix_size + 1;
    if (*newlength > limit)
        *newlength = limit;
    int ret = png_inflate_claim(png_ptr, png_ptr->chunk_name);
    if (ret == 1)
        return -7;
    if (ret != 0)
        return ret;
    std::size_t input_size = chunklength - prefix_size;
    ret = png_inflate(png_ptr, png_ptr->chunk_name,
                      png_ptr->read_buffer + prefix_size, &input_size, nullptr,
                      newlength);
    if (ret == 0)
        return -7;
    if (ret != 1) {
        png_ptr->zowner = 0;
        return ret;
    }
    if (inflateReset(&png_ptr->zstream) != 0) {
        png_zstream_error(png_ptr, 1);
        return -7;
    }
    const std::size_t size = *newlength;
    auto* new_buffer = static_cast<uint8*>(
        png_malloc_base(png_ptr, prefix_size + size + 1));
    if (new_buffer == nullptr) {
        png_zstream_error(png_ptr, -4);
        png_ptr->zowner = 0;
        return -4;
    }
    std::memset(new_buffer, 0, prefix_size + size + 1);
    // TERAMATI quirk: input_size is NOT reset before the second inflate.
    ret = png_inflate(png_ptr, png_ptr->chunk_name,
                      png_ptr->read_buffer + prefix_size, &input_size,
                      new_buffer + prefix_size, newlength);
    if (ret == 0) {
        png_free(png_ptr, new_buffer);
        return -7;
    }
    if (ret != 1 || *newlength != size) {
        png_free(png_ptr, new_buffer);
        png_ptr->zowner = 0;
        return ret != 1 ? ret : -7;
    }
    new_buffer[prefix_size + size] = 0;
    std::memcpy(new_buffer, png_ptr->read_buffer, prefix_size);
    uint8* old_buffer = png_ptr->read_buffer;
    png_ptr->read_buffer = new_buffer;
    png_ptr->read_buffer_size = prefix_size + size + 1;
    png_free(png_ptr, old_buffer);
    if (input_size != chunklength - prefix_size)
        png_chunk_benign_error(png_ptr, "extra compressed data");
    png_ptr->zowner = 0;
    return 1;
}

// ---------------------------------------------------------------------------
// iCCP
// ---------------------------------------------------------------------------

void png_handle_iCCP(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if (!check_not_after_plte_idat(png_ptr, length))
        return;
    const char* errmsg = nullptr;
    uint32 remaining = length;
    bool crc_done = false;
    if (length <= 13) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "too short");
        return;
    }
    if ((png_ptr->colorspace.flags & 0x8000) != 0) {
        png_crc_finish(png_ptr, length);
        return;
    }
    if ((png_ptr->colorspace.flags & 4) != 0) {
        errmsg = "too many profiles";
        goto error;
    }
    {
        const uint32 prefix = length > 81 ? 81 : length;
        if (!ensure_read_buffer(png_ptr, prefix)) {
            errmsg = "out of memory";
            goto error;
        }
        png_crc_read(png_ptr, png_ptr->read_buffer, prefix);
        remaining = length - prefix;
        if (remaining < 11 && length < 81) {
            // Whole chunk read but still too small for name+compression+132
            // byte profile header checks below handle the general case.
        }
        std::size_t name_length = 0;
        while (name_length < prefix && name_length <= 79 &&
               png_ptr->read_buffer[name_length] != 0)
            ++name_length;
        if (name_length == 0 || name_length > 79 ||
            name_length >= prefix) {
            errmsg = "bad keyword";
            goto error;
        }
        if (name_length + 1 >= prefix ||
            png_ptr->read_buffer[name_length + 1] != 0) {
            errmsg = "bad compression method";
            goto error;
        }
        if (png_inflate_claim(png_ptr, make_chunk_name("iCCP")) != 0) {
            errmsg = png_ptr->zstream.msg;
            goto error;
        }
        if (!ensure_read_buffer(png_ptr, 132 + prefix)) {
            errmsg = "out of memory";
            goto error;
        }
        // Profile header is inflated into a scratch area past the prefix;
        // shortcut: single read_buffer, upgrade if a caller needs the
        // original two-buffer split preserved byte for byte.
        uint8 profile_header[132];
        uint32 chunk_bytes = remaining;
        std::size_t out_size = sizeof(profile_header);
        png_ptr->zstream.next_in = png_ptr->read_buffer + name_length + 2;
        png_ptr->zstream.avail_in =
            static_cast<uint32>(prefix - (name_length + 2));
        int ret = png_inflate_read(png_ptr, png_ptr->read_buffer, &chunk_bytes,
                                   profile_header, &out_size, 0);
        remaining = chunk_bytes;
        if (out_size != 0) {
            errmsg = png_ptr->zstream.msg;
            goto error;
        }
        (void)ret;
        const uint32 profile_length = png_get_uint_32(profile_header);
        if (png_icc_check_length(png_ptr, &png_ptr->colorspace,
                                 reinterpret_cast<const char*>(
                                     png_ptr->read_buffer),
                                 profile_length) == 0 ||
            png_icc_check_header(png_ptr, &png_ptr->colorspace,
                                 reinterpret_cast<const char*>(
                                     png_ptr->read_buffer),
                                 profile_length, profile_header,
                                 png_ptr->color_type) == 0) {
            errmsg = nullptr;
            goto error;
        }
        const uint32 tag_count = png_get_uint_32(profile_header + 128);
        char name_copy[80];
        std::memcpy(name_copy, png_ptr->read_buffer, name_length + 1);
        if (!ensure_read_buffer(png_ptr, profile_length)) {
            errmsg = "out of memory";
            goto error;
        }
        std::memcpy(png_ptr->read_buffer, profile_header, 132);
        std::size_t tag_bytes = static_cast<std::size_t>(tag_count) * 12;
        if (tag_bytes > profile_length - 132)
            tag_bytes = profile_length - 132;
        out_size = tag_bytes;
        png_inflate_read(png_ptr, png_ptr->read_buffer, &chunk_bytes,
                         png_ptr->read_buffer + 132, &out_size, 0);
        remaining = chunk_bytes;
        if (png_icc_check_tag_table(png_ptr, &png_ptr->colorspace, name_copy,
                                    profile_length,
                                    png_ptr->read_buffer) == 0) {
            errmsg = nullptr;
            goto error;
        }
        out_size = profile_length - 132 - tag_bytes;
        png_inflate_read(png_ptr, png_ptr->read_buffer, &chunk_bytes,
                         png_ptr->read_buffer + 132 + tag_bytes, &out_size, 1);
        remaining = chunk_bytes;
        if (remaining != 0) {
            if ((png_ptr->flags & 0x100000u) == 0)
                errmsg = "extra compressed data";
            else
                png_chunk_warning(png_ptr, "extra compressed data");
        }
        png_crc_finish(png_ptr, remaining);
        crc_done = true;
        png_icc_set_sRGB(png_ptr, &png_ptr->colorspace, png_ptr->read_buffer,
                         png_ptr->zstream.total_out);
        png_free_data(png_ptr, info_ptr, 0x10, 0);
        auto* iccp_name = static_cast<char*>(
            png_malloc_base(png_ptr, name_length + 1));
        if (iccp_name == nullptr) {
            png_ptr->colorspace.flags |= 0x8000;
            png_colorspace_sync(png_ptr, info_ptr);
            png_chunk_benign_error(png_ptr, "out of memory");
            return;
        }
        std::memcpy(iccp_name, name_copy, name_length + 1);
        info_ptr->iccp_name = iccp_name;
        info_ptr->free_me |= 0x10;
        info_ptr->valid |= 0x1000;
        info_ptr->iccp_proflen = profile_length;
        info_ptr->iccp_profile = png_ptr->read_buffer;
        png_ptr->read_buffer = nullptr;
        png_ptr->read_buffer_size = 0;
        png_colorspace_sync(png_ptr, info_ptr);
        if (errmsg != nullptr)
            png_chunk_benign_error(png_ptr, errmsg);
        return;
    }
error:
    png_ptr->zowner = 0;
    if (!crc_done)
        png_crc_finish(png_ptr, remaining);
    png_ptr->colorspace.flags |= 0x8000;
    png_colorspace_sync(png_ptr, info_ptr);
    if (errmsg != nullptr)
        png_chunk_benign_error(png_ptr, errmsg);
}

// ---------------------------------------------------------------------------
// sPLT / tRNS / bKGD / eXIf / hIST / pHYs / oFFs
// ---------------------------------------------------------------------------

void png_handle_sPLT(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    const int gate = chunk_cache_gate(png_ptr, length);
    if (gate == 1)
        return;
    if (gate == 2) {
        png_warning(png_ptr, "No space in chunk cache for sPLT");
        return;
    }
    if (!check_ihdr(png_ptr))
        return;
    if (!check_not_after_idat(png_ptr, length))
        return;
    if (!ensure_read_buffer(png_ptr, static_cast<std::size_t>(length) + 1)) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "out of memory");
        return;
    }
    uint8* buffer = png_ptr->read_buffer;
    png_crc_read(png_ptr, buffer, length);
    if (png_crc_finish(png_ptr, 0) != 0)
        return;
    buffer[length] = 0;
    uint8* entry_start =
        buffer + std::strlen(reinterpret_cast<const char*>(buffer)) + 1;
    if (length < 2 || entry_start > buffer + length - 2) {
        png_warning(png_ptr, "malformed sPLT chunk");
        return;
    }
    const uint8 depth = *entry_start++;
    const std::size_t entry_size = depth == 8 ? 6 : 10;
    const std::size_t data_length =
        static_cast<std::size_t>(buffer + length - entry_start);
    if (data_length % entry_size != 0) {
        png_warning(png_ptr, "sPLT chunk has bad length");
        return;
    }
    const std::size_t nentries = data_length / entry_size;
    auto* entries = static_cast<L14PngSPLTEntry*>(
        png_malloc_warn(png_ptr, nentries * sizeof(L14PngSPLTEntry)));
    if (entries == nullptr) {
        png_warning(png_ptr, "sPLT chunk requires too much memory");
        return;
    }
    for (std::size_t i = 0; i < nentries; ++i) {
        const uint8* p = entry_start + i * entry_size;
        if (depth == 8) {
            entries[i].red = p[0];
            entries[i].green = p[1];
            entries[i].blue = p[2];
            entries[i].alpha = p[3];
            entries[i].frequency = png_get_uint_16(p + 4);
        } else {
            entries[i].red = png_get_uint_16(p);
            entries[i].green = png_get_uint_16(p + 2);
            entries[i].blue = png_get_uint_16(p + 4);
            entries[i].alpha = png_get_uint_16(p + 6);
            entries[i].frequency = png_get_uint_16(p + 8);
        }
    }
    L14PngSPLT palette;
    palette.name = reinterpret_cast<char*>(buffer);
    palette.depth = depth;
    palette.entries = entries;
    palette.nentries = static_cast<int32>(nentries);
    png_set_sPLT(png_ptr, info_ptr, &palette, 1);
    png_free(png_ptr, entries);
}

void png_handle_tRNS(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if (!check_not_after_idat(png_ptr, length))
        return;
    if ((info_ptr->valid & 0x10) != 0) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "duplicate");
        return;
    }
    uint8 buf[256];
    if (png_ptr->color_type == 3) {
        if ((png_ptr->mode & 2) == 0) {
            png_crc_finish(png_ptr, length);
            png_chunk_benign_error(png_ptr, "out of place");
            return;
        }
        if (length > 256 || length - 1 >= png_ptr->num_palette) {
            png_crc_finish(png_ptr, length);
            png_chunk_benign_error(png_ptr, "invalid");
            return;
        }
        png_ptr->num_trans = static_cast<uint16>(length);
        png_crc_read(png_ptr, buf, length);
    } else if (png_ptr->color_type == 2) {
        if (length != 6) {
            png_crc_finish(png_ptr, length);
            png_chunk_benign_error(png_ptr, "invalid");
            return;
        }
        png_ptr->num_trans = 1;
        png_crc_read(png_ptr, buf, 6);
        png_ptr->trans_color.red = png_get_uint_16(buf);
        png_ptr->trans_color.green = png_get_uint_16(buf + 2);
        png_ptr->trans_color.blue = png_get_uint_16(buf + 4);
    } else if (png_ptr->color_type == 0) {
        if (length != 2) {
            png_crc_finish(png_ptr, length);
            png_chunk_benign_error(png_ptr, "invalid");
            return;
        }
        png_ptr->num_trans = 1;
        png_crc_read(png_ptr, buf, 2);
        png_ptr->trans_color.gray = png_get_uint_16(buf);
    } else {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "invalid with alpha channel");
        return;
    }
    if (png_crc_finish(png_ptr, 0) != 0) {
        png_ptr->num_trans = 0;
        return;
    }
    png_set_tRNS(png_ptr, info_ptr, buf, png_ptr->num_trans,
                 &png_ptr->trans_color);
}

void png_handle_bKGD(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if ((png_ptr->mode & 4) != 0 ||
        (png_ptr->color_type == 3 && (png_ptr->mode & 2) == 0)) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "out of place");
        return;
    }
    if ((info_ptr->valid & 0x20) != 0) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "duplicate");
        return;
    }
    const uint32 true_length =
        png_ptr->color_type == 3 ? 1 : ((png_ptr->color_type & 2) != 0 ? 6 : 2);
    if (length != true_length) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "invalid");
        return;
    }
    uint8 buf[6];
    png_crc_read(png_ptr, buf, length);
    if (png_crc_finish(png_ptr, 0) != 0)
        return;
    L14PngColor16 background{};
    if (png_ptr->color_type == 3) {
        background.index = buf[0];
        if (info_ptr->num_palette != 0) {
            if (buf[0] >= info_ptr->num_palette) {
                png_chunk_benign_error(png_ptr, "invalid index");
                return;
            }
            background.red = info_ptr->palette[buf[0]].red;
            background.green = info_ptr->palette[buf[0]].green;
            background.blue = info_ptr->palette[buf[0]].blue;
        }
        background.gray = 0;
    } else if ((png_ptr->color_type & 2) != 0) {
        background.red = png_get_uint_16(buf);
        background.green = png_get_uint_16(buf + 2);
        background.blue = png_get_uint_16(buf + 4);
        background.gray = 0;
    } else {
        background.gray = png_get_uint_16(buf);
        background.red = background.gray;
        background.green = background.gray;
        background.blue = background.gray;
    }
    png_set_bKGD(png_ptr, info_ptr, &background);
}

void png_handle_eXIf(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if (length <= 1) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "too short");
        return;
    }
    if (info_ptr == nullptr || (info_ptr->valid & 0x10000) != 0) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "duplicate");
        return;
    }
    info_ptr->free_me |= 0x8000;
    info_ptr->eXIf_buf =
        static_cast<uint8*>(png_malloc_warn(png_ptr, length));
    if (info_ptr->eXIf_buf == nullptr) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "out of memory");
        return;
    }
    for (uint32 i = 0; i < length; ++i) {
        png_crc_read(png_ptr, info_ptr->eXIf_buf + i, 1);
        if (i == 1) {
            const uint8 b0 = info_ptr->eXIf_buf[0];
            const uint8 b1 = info_ptr->eXIf_buf[1];
            if (((b1 | 4) != 0x4d) && b0 != b1) {
                // TERAMATI: crc_finish(length) even though only 2 bytes
                // have been read so far.
                png_crc_finish(png_ptr, length);
                png_chunk_benign_error(png_ptr,
                                       "incorrect byte-order specifier");
                return;
            }
        }
    }
    if (png_crc_finish(png_ptr, 0) != 0)
        return; // TERAMATI: eXIf_buf is not freed on CRC error.
    png_set_eXIf_1(png_ptr, info_ptr, static_cast<int32>(length),
                   info_ptr->eXIf_buf);
    png_free(png_ptr, info_ptr->eXIf_buf);
    info_ptr->eXIf_buf = nullptr;
}

void png_handle_hIST(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if ((png_ptr->mode & 6) != 2) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "out of place");
        return;
    }
    if ((info_ptr->valid & 0x40) != 0) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "duplicate");
        return;
    }
    if (length > 0x201 || length / 2 != png_ptr->num_palette) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "invalid");
        return;
    }
    uint16 hist[256];
    const uint32 num = length / 2;
    for (uint32 i = 0; i < num; ++i) {
        uint8 buf[2];
        png_crc_read(png_ptr, buf, 2);
        hist[i] = png_get_uint_16(buf);
    }
    if (png_crc_finish(png_ptr, length - 2 * num) != 0)
        return;
    png_set_hIST(png_ptr, info_ptr, hist);
}

void png_handle_pHYs(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if (!check_not_after_idat(png_ptr, length))
        return;
    if ((info_ptr->valid & 0x80) != 0) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "duplicate");
        return;
    }
    if (length != 9) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "invalid");
        return;
    }
    uint8 buf[9];
    png_crc_read(png_ptr, buf, 9);
    if (png_crc_finish(png_ptr, 0) != 0)
        return;
    png_set_pHYs(png_ptr, info_ptr, png_get_uint_32(buf),
                 png_get_uint_32(buf + 4), buf[8]);
}

void png_handle_oFFs(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if (!check_not_after_idat(png_ptr, length))
        return;
    if ((info_ptr->valid & 0x100) != 0) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "duplicate");
        return;
    }
    if (length != 9) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "invalid");
        return;
    }
    uint8 buf[9];
    png_crc_read(png_ptr, buf, 9);
    if (png_crc_finish(png_ptr, 0) != 0)
        return;
    png_set_oFFs(png_ptr, info_ptr, png_get_int_32(buf),
                  png_get_int_32(buf + 4), buf[8]);
}

// ---------------------------------------------------------------------------
// pCAL / sCAL / tIME
// ---------------------------------------------------------------------------

void png_handle_pCAL(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if (!check_not_after_idat(png_ptr, length))
        return;
    if ((info_ptr->valid & 0x400) != 0) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "duplicate");
        return;
    }
    if (!ensure_read_buffer(png_ptr, static_cast<std::size_t>(length) + 1)) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "out of memory");
        return;
    }
    uint8* buffer = png_ptr->read_buffer;
    png_crc_read(png_ptr, buffer, length);
    if (png_crc_finish(png_ptr, 0) != 0)
        return;
    buffer[length] = 0;
    const std::size_t purpose_length =
        std::strlen(reinterpret_cast<const char*>(buffer));
    if (length - purpose_length <= 12) {
        png_chunk_benign_error(png_ptr, "invalid");
        return;
    }
    uint8* p = buffer + purpose_length + 1;
    const int32 x0 = png_get_int_32(p);
    const int32 x1 = png_get_int_32(p + 4);
    const int type = p[8];
    const int nparams = p[9];
    const int expected = type == 0 ? 2 : (type == 1 || type == 2) ? 3
                           : type == 3                            ? 4
                                                                  : -1;
    if (expected >= 0 && nparams != expected) {
        png_chunk_benign_error(png_ptr, "invalid parameter count");
        return;
    }
    if (type >= 4)
        png_chunk_benign_error(png_ptr, "unrecognized equation type");
    // TERAMATI: unknown equation type still continues below.
    char* units = reinterpret_cast<char*>(p + 10);
    const std::size_t units_length = std::strlen(units);
    char* param_start = units + units_length + 1;
    auto** params = static_cast<char**>(
        png_malloc_warn(png_ptr, sizeof(char*) * (nparams > 0 ? nparams : 1)));
    if (params == nullptr) {
        png_chunk_benign_error(png_ptr, "out of memory");
        return;
    }
    char* cur = param_start;
    for (int i = 0; i < nparams; ++i) {
        if (cur > reinterpret_cast<char*>(buffer + length)) {
            png_free(png_ptr, params);
            png_chunk_benign_error(png_ptr, "invalid data");
            return;
        }
        params[i] = cur;
        cur += std::strlen(cur) + 1;
    }
    png_set_pCAL(png_ptr, info_ptr, reinterpret_cast<const char*>(buffer), x0,
                 x1, type, nparams, units, params);
    png_free(png_ptr, params);
}

void png_handle_sCAL(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if (!check_not_after_idat(png_ptr, length))
        return;
    if ((info_ptr->valid & 0x4000) != 0) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "duplicate");
        return;
    }
    if (length <= 3) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "invalid");
        return;
    }
    if (!ensure_read_buffer(png_ptr, static_cast<std::size_t>(length) + 1)) {
        // TERAMATI: benign error before crc_finish on malloc failure.
        png_chunk_benign_error(png_ptr, "out of memory");
        png_crc_finish(png_ptr, length);
        return;
    }
    uint8* buffer = png_ptr->read_buffer;
    png_crc_read(png_ptr, buffer, length);
    buffer[length] = 0; // TERAMATI: set before crc_finish.
    if (png_crc_finish(png_ptr, 0) != 0)
        return;
    const int unit = buffer[0];
    if (static_cast<uint32>(unit - 1) >= 2) {
        png_chunk_benign_error(png_ptr, "invalid unit");
        return;
    }
    int state = 0;
    std::size_t i = 1;
    if (png_check_fp_number(reinterpret_cast<const char*>(buffer), length,
                            &state, &i) == 0 ||
        i >= length || buffer[i] != 0) {
        png_chunk_benign_error(png_ptr, "bad width format");
        return;
    }
    if ((state & 0x188) != 0x108) {
        png_chunk_benign_error(png_ptr, "non-positive width");
        return;
    }
    const std::size_t width_end = i;
    ++i;
    state = 0;
    if (png_check_fp_number(reinterpret_cast<const char*>(buffer), length,
                            &state, &i) == 0 ||
        i != length) {
        png_chunk_benign_error(png_ptr, "bad height format");
        return;
    }
    if ((state & 0x188) != 0x108) {
        png_chunk_benign_error(png_ptr, "non-positive height");
        return;
    }
    png_set_sCAL_s(png_ptr, info_ptr, unit,
                   reinterpret_cast<const char*>(buffer + 1),
                   reinterpret_cast<const char*>(buffer + width_end + 1));
}

void png_handle_tIME(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    if (!check_ihdr(png_ptr))
        return;
    if ((info_ptr->valid & 0x200) != 0) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "duplicate");
        return;
    }
    if ((png_ptr->mode & 4) != 0)
        png_ptr->mode |= 8;
    if (length != 7) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "invalid");
        return;
    }
    uint8 buf[7];
    png_crc_read(png_ptr, buf, 7);
    if (png_crc_finish(png_ptr, 0) != 0)
        return;
    // Zero-init: png_set_tIME copies the whole 8-byte struct, so
    // the pad byte at +7 otherwise leaks stack garbage into
    // info->mod_time (snapshot diff @0xaf, wave15png triage).
    L14PngTime mod_time{};
    mod_time.year = png_get_uint_16(buf);
    mod_time.month = buf[2];
    mod_time.day = buf[3];
    mod_time.hour = buf[4];
    mod_time.minute = buf[5];
    mod_time.second = buf[6];
    png_set_tIME(png_ptr, info_ptr, &mod_time);
}

// ---------------------------------------------------------------------------
// tEXt / zTXt / iTXt
// ---------------------------------------------------------------------------

void png_handle_tEXt(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    const int gate = chunk_cache_gate(png_ptr, length);
    if (gate == 1)
        return;
    if (gate == 2) {
        png_chunk_benign_error(png_ptr, "no space in chunk cache");
        return;
    }
    if (!check_ihdr(png_ptr))
        return;
    if ((png_ptr->mode & 4) != 0)
        png_ptr->mode |= 8;
    if (!ensure_read_buffer(png_ptr, static_cast<std::size_t>(length) + 1)) {
        // TERAMATI quirk: no crc_finish on this malloc-failure path.
        png_chunk_warning(png_ptr, "insufficient memory to read chunk");
        png_chunk_benign_error(png_ptr, "out of memory");
        return;
    }
    uint8* buffer = png_ptr->read_buffer;
    png_crc_read(png_ptr, buffer, length);
    if (png_crc_finish(png_ptr, 0) != 0)
        return;
    buffer[length] = 0;
    char* key = reinterpret_cast<char*>(buffer);
    char* text = key + std::strlen(key) + 1;
    if (text == reinterpret_cast<char*>(buffer + length + 1))
        --text;
    L14PngText text_info{};
    text_info.compression = -1;
    text_info.key = key;
    text_info.text = text;
    text_info.text_length = std::strlen(text);
    text_info.itxt_length = 0;
    text_info.lang = nullptr;
    text_info.lang_key = nullptr;
    if (png_set_text_2(png_ptr, info_ptr, &text_info, 1) != 0)
        png_warning(png_ptr, "Insufficient memory to process text chunk");
}

void png_handle_zTXt(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    const int gate = chunk_cache_gate(png_ptr, length);
    if (gate == 1)
        return;
    if (gate == 2) {
        png_chunk_benign_error(png_ptr, "no space in chunk cache");
        return;
    }
    if (!check_ihdr(png_ptr))
        return;
    if ((png_ptr->mode & 4) != 0)
        png_ptr->mode |= 8;
    // TERAMATI: read_buffer is length (not length+1) here.
    if (!ensure_read_buffer(png_ptr, length)) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "out of memory");
        return;
    }
    uint8* buffer = png_ptr->read_buffer;
    png_crc_read(png_ptr, buffer, length);
    if (png_crc_finish(png_ptr, 0) != 0)
        return;
    std::size_t keyword = 0;
    while (keyword < length && buffer[keyword] != 0)
        ++keyword;
    if (length == 0 || keyword == 0 || keyword - 1 > 78) {
        png_chunk_benign_error(png_ptr, "bad keyword");
        return;
    }
    if (keyword + 3 > length) {
        png_chunk_benign_error(png_ptr, "truncated");
        return;
    }
    if (buffer[keyword + 1] != 0) {
        png_chunk_benign_error(png_ptr, "unknown compression type");
        return;
    }
    const std::size_t prefix = keyword + 2;
    std::size_t newlength = static_cast<std::size_t>(-1);
    const int ret = png_decompress_chunk(png_ptr, length, prefix, &newlength);
    if (ret == 1) {
        if (png_ptr->read_buffer == nullptr) {
            png_chunk_benign_error(png_ptr, "Read failure in png_handle_zTXt");
            return;
        }
        buffer = png_ptr->read_buffer;
        buffer[prefix + newlength] = 0;
        L14PngText text_info{};
        text_info.compression = 0;
        text_info.key = reinterpret_cast<char*>(buffer);
        text_info.text = reinterpret_cast<char*>(buffer + prefix);
        text_info.text_length = newlength;
        text_info.itxt_length = 0;
        text_info.lang = nullptr;
        text_info.lang_key = nullptr;
        if (png_set_text_2(png_ptr, info_ptr, &text_info, 1) != 0)
            png_chunk_benign_error(png_ptr, "insufficient memory");
    } else if (png_ptr->zstream.msg != nullptr) {
        png_chunk_benign_error(png_ptr, png_ptr->zstream.msg);
    }
}

void png_handle_iTXt(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                     uint32 length) {
    const int gate = chunk_cache_gate(png_ptr, length);
    if (gate == 1)
        return;
    if (gate == 2) {
        png_chunk_benign_error(png_ptr, "no space in chunk cache");
        return;
    }
    if (!check_ihdr(png_ptr))
        return;
    if ((png_ptr->mode & 4) != 0)
        png_ptr->mode |= 8;
    if (!ensure_read_buffer(png_ptr, static_cast<std::size_t>(length) + 1)) {
        png_chunk_warning(png_ptr, "insufficient memory to read chunk");
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "out of memory");
        return;
    }
    uint8* buffer = png_ptr->read_buffer;
    png_crc_read(png_ptr, buffer, length);
    if (png_crc_finish(png_ptr, 0) != 0)
        return;
    buffer[length] = 0;
    std::size_t keyword = 0;
    while (keyword < length && buffer[keyword] != 0)
        ++keyword;
    if (length == 0 || keyword == 0 || keyword - 1 > 78) {
        png_chunk_benign_error(png_ptr, "bad keyword");
        return;
    }
    if (keyword + 5 > length) {
        png_chunk_benign_error(png_ptr, "truncated");
        return;
    }
    const int flag = buffer[keyword + 1];
    if (flag != 0 && (flag != 1 || buffer[keyword + 2] != 0)) {
        png_chunk_benign_error(png_ptr, "bad compression info");
        return;
    }
    std::size_t lang = keyword + 3;
    std::size_t lang_key = lang;
    while (lang_key <= length && buffer[lang_key] != 0)
        ++lang_key;
    ++lang_key;
    std::size_t prefix = lang_key;
    while (prefix <= length && buffer[prefix] != 0)
        ++prefix;
    ++prefix;
    std::size_t itxt_length;
    if (flag == 0) {
        if (prefix > length) {
            png_chunk_benign_error(png_ptr, "truncated");
            return;
        }
        itxt_length = length - prefix;
    } else {
        if (prefix >= length) {
            png_chunk_benign_error(png_ptr, "truncated");
            return;
        }
        itxt_length = static_cast<std::size_t>(-1);
        const int ret =
            png_decompress_chunk(png_ptr, length, prefix, &itxt_length);
        if (ret != 1) {
            if (png_ptr->zstream.msg != nullptr)
                png_chunk_benign_error(png_ptr, png_ptr->zstream.msg);
            return;
        }
        buffer = png_ptr->read_buffer;
    }
    buffer[prefix + itxt_length] = 0;
    L14PngText text_info{};
    text_info.compression = flag != 0 ? 2 : 1;
    text_info.key = reinterpret_cast<char*>(buffer);
    text_info.text = reinterpret_cast<char*>(buffer + prefix);
    text_info.text_length = 0;
    text_info.itxt_length = itxt_length;
    text_info.lang = reinterpret_cast<char*>(buffer + lang);
    text_info.lang_key = reinterpret_cast<char*>(buffer + lang_key);
    if (png_set_text_2(png_ptr, info_ptr, &text_info, 1) != 0)
        png_chunk_benign_error(png_ptr, "insufficient memory");
}

// ---------------------------------------------------------------------------
// Unknown chunks
// ---------------------------------------------------------------------------

int png_cache_unknown_chunk(L14PngStruct* png_ptr, uint32 length) {
    if (png_ptr->unknown_chunk.data != nullptr) {
        png_free(png_ptr, png_ptr->unknown_chunk.data);
        png_ptr->unknown_chunk.data = nullptr;
    }
    const std::size_t limit = png_ptr->user_chunk_malloc_max;
    if (limit + 1 > 1 && limit < length) {
        png_crc_finish(png_ptr, length);
        png_chunk_benign_error(png_ptr, "unknown chunk exceeds memory limits");
        return 0;
    }
    png_ptr->unknown_chunk.name[0] =
        static_cast<char>(png_ptr->chunk_name >> 24);
    png_ptr->unknown_chunk.name[1] =
        static_cast<char>(png_ptr->chunk_name >> 16);
    png_ptr->unknown_chunk.name[2] =
        static_cast<char>(png_ptr->chunk_name >> 8);
    png_ptr->unknown_chunk.name[3] = static_cast<char>(png_ptr->chunk_name);
    png_ptr->unknown_chunk.name[4] = '\0';
    png_ptr->unknown_chunk.size = length;
    png_ptr->unknown_chunk.location = static_cast<uint8>(png_ptr->mode);
    if (length > 0) {
        png_ptr->unknown_chunk.data =
            static_cast<uint8*>(png_malloc_warn(png_ptr, length));
        if (png_ptr->unknown_chunk.data == nullptr) {
            png_crc_finish(png_ptr, length);
            png_chunk_benign_error(png_ptr,
                                   "unknown chunk exceeds memory limits");
            return 0;
        }
        png_crc_read(png_ptr, png_ptr->unknown_chunk.data, length);
    } else {
        png_ptr->unknown_chunk.data = nullptr;
    }
    png_crc_finish(png_ptr, 0);
    return 1;
}

void png_handle_unknown(L14PngStruct* png_ptr, L14PngInfo* info_ptr,
                        uint32 length, int keep) {
    const bool ancillary = ((png_ptr->chunk_name >> 24) & 0x20u) != 0;
    int handled = 0;
    bool save = false;
    if (png_ptr->read_user_chunk_fn != nullptr) {
        if (png_cache_unknown_chunk(png_ptr, length) == 0)
            goto done;
        handled = png_ptr->read_user_chunk_fn(png_ptr, &png_ptr->unknown_chunk);
        if (handled < 0) {
            png_chunk_error(png_ptr, "error in user chunk");
            return;
        }
        if (handled > 0) {
            handled = 1;
            goto done;
        }
        handled = 0;
        if (keep > 1) {
            save = keep == 3 || (keep == 2 && ancillary);
            goto maybe_save;
        }
        if (png_ptr->unknown_default > 1) {
            save = keep == 2 && ancillary;
            goto maybe_save;
        }
        png_chunk_warning(png_ptr, "Saving unknown chunk:");
        png_app_warning(
            png_ptr,
            "forcing save of an unhandled chunk; please call "
            "png_set_keep_unknown_chunks");
        save = ancillary;
        goto maybe_save;
    }
    if (keep == 0)
        keep = png_ptr->unknown_default;
    if (keep == 3 || (keep == 2 && ancillary)) {
        // TERAMATI quirk: csinc makes keep 3->4 (or 2->3) on cache success,
        // and the save check below only accepts keep==3, so an ALWAYS (3)
        // chunk is cached but not saved; IF_SAFE (2, ancillary) is saved.
        keep = png_cache_unknown_chunk(png_ptr, length) != 0 ? keep + 1 : 1;
        save = keep == 3 || (keep == 2 && ancillary);
        goto maybe_save;
    }
    png_crc_finish(png_ptr, length);
    save = keep == 2 && ancillary;
maybe_save:
    if (save) {
        const uint32 cache = png_ptr->user_chunk_cache_max;
        if (cache != 0) {
            if (cache == 1)
                goto done;
            if (cache == 2) {
                png_ptr->user_chunk_cache_max = 1;
                png_chunk_benign_error(png_ptr, "no space in chunk cache");
                goto done;
            }
            png_ptr->user_chunk_cache_max = cache - 1;
        }
        png_set_unknown_chunks(png_ptr, info_ptr, &png_ptr->unknown_chunk, 1);
        handled = 1;
    }
done:
    if (png_ptr->unknown_chunk.data != nullptr) {
        png_free(png_ptr, png_ptr->unknown_chunk.data);
        png_ptr->unknown_chunk.data = nullptr;
    }
    if (handled == 0 && !ancillary)
        png_chunk_error(png_ptr, "unhandled critical chunk");
}

// ---------------------------------------------------------------------------
// Row combining / interlace expansion
// ---------------------------------------------------------------------------

void png_combine_row(L14PngStruct* png_ptr, uint8* dp, int display) {
    // TERAMATI mask tables dumped from .rodata 0x717280 / 0x717310.
    static const uint32 row_mask[2][3][6] = {
        {{0x01010101u, 0x10101010u, 0x11111111u, 0x44444444u, 0x55555555u,
          0xaaaaaaaau},
         {0x00030003u, 0x03000300u, 0x03030303u, 0x30303030u, 0x33333333u,
          0xccccccccu},
         {0x0000000fu, 0x000f0000u, 0x000f000fu, 0x0f000f00u, 0x0f0f0f0fu,
          0xf0f0f0f0u}},
        {{0x80808080u, 0x08080808u, 0x88888888u, 0x22222222u, 0xaaaaaaaau,
          0x55555555u},
         {0x00c000c0u, 0xc000c000u, 0xc0c0c0c0u, 0x0c0c0c0cu, 0xccccccccu,
          0x33333333u},
         {0x000000f0u, 0x00f00000u, 0x00f000f0u, 0xf000f000u, 0xf0f0f0f0u,
          0x0f0f0f0fu}}};
    static const uint32 display_mask[2][3][3] = {
        {{0xf0f0f0f0u, 0xccccccccu, 0xaaaaaaaau},
         {0xff00ff00u, 0xf0f0f0f0u, 0xccccccccu},
         {0xffff0000u, 0xff00ff00u, 0xf0f0f0f0u}},
        {{0xf0f0f0f0u, 0x33333333u, 0x55555555u},
         {0xff00ff00u, 0x0f0f0f0fu, 0x33333333u},
         {0xffff0000u, 0xff00ff00u, 0x0f0f0f0fu}}};

    const unsigned pixel_depth = png_ptr->transformed_pixel_depth;
    if (pixel_depth == 0) {
        png_error(png_ptr, "internal row logic error");
        return;
    }
    const uint8* sp = png_ptr->row_buf + 1;
    const uint32 width = png_ptr->width;
    const unsigned pass = png_ptr->pass;
    const std::size_t rowbytes =
        pixel_depth >= 8
            ? static_cast<std::size_t>(width) * (pixel_depth >> 3)
            : (static_cast<std::size_t>(width) * pixel_depth + 7) >> 3;
    if (png_ptr->info_rowbytes != 0 && png_ptr->info_rowbytes != rowbytes) {
        png_error(png_ptr, "internal row size calculation error");
        return;
    }
    if (width == 0) {
        png_error(png_ptr, "internal row width error");
        return;
    }
    const std::size_t row_width =
        static_cast<std::size_t>(width) * pixel_depth;
    uint8 end_byte = 0;
    unsigned end_mask = 0;
    uint8* end_ptr = nullptr;
    if ((row_width & 7) != 0) {
        end_ptr = dp + rowbytes - 1;
        end_byte = *end_ptr;
        if ((png_ptr->transformations & 0x10000u) != 0)
            end_mask = 0xffu << (row_width & 7);
        else
            end_mask = 0xffu >> (row_width & 7);
    }

    bool combine = false;
    unsigned start_bit = 0;
    if (png_ptr->interlaced != 0 && pass <= 5 &&
        (png_ptr->transformations & 2) != 0) {
        if (display == 1) {
            if ((pass & 1) != 0) {
                combine = true;
                start_bit = 1;
            }
        } else if (display == 0) {
            combine = true;
            start_bit = pass & 1;
        }
    }
    if (!combine) {
        std::memcpy(dp, sp, rowbytes);
        if (end_ptr != nullptr)
            *end_ptr = static_cast<uint8>((*end_ptr & ~end_mask) |
                                          (end_mask & end_byte));
        return;
    }

    const unsigned start = start_bit << (3 - ((pass + 1) >> 1));
    if (width <= (start & 7))
        return;

    if (pixel_depth <= 7) {
        const unsigned index = pixel_depth == 1 ? 0 : pixel_depth == 2 ? 1 : 2;
        uint32 mask;
        if ((png_ptr->transformations & 0x10000u) != 0) {
            mask = display != 0 ? display_mask[1][index][pass >> 1]
                                : row_mask[1][index][pass];
        } else {
            mask = display != 0 ? display_mask[0][index][pass >> 1]
                                : row_mask[0][index][pass];
        }
        const unsigned pixels_per_byte = 8 / pixel_depth;
        uint32 remaining = width;
        uint8* d = dp;
        const uint8* s = sp;
        for (;;) {
            const unsigned m = mask & 0xffu;
            if (m != 0) {
                if (m == 0xff)
                    *d = *s;
                else
                    *d = static_cast<uint8>((*d & ~m) | (*s & m));
            }
            ++d;
            ++s;
            mask = (mask >> 8) | (mask << 24);
            remaining -= pixels_per_byte;
            if (remaining == 0 || remaining > width)
                break;
        }
        if (end_ptr != nullptr)
            *end_ptr = static_cast<uint8>((*end_ptr & ~end_mask) |
                                          (end_mask & end_byte));
        return;
    }

    if ((pixel_depth & 7) != 0) {
        png_error(png_ptr, "invalid user transform pixel depth");
        return;
    }
    const std::size_t bytes_per_pixel = pixel_depth >> 3;
    const std::size_t start_offset = start * bytes_per_pixel;
    std::size_t remaining =
        static_cast<std::size_t>(width) * bytes_per_pixel - start_offset;
    std::size_t stride = bytes_per_pixel;
    if (display != 0) {
        const std::size_t display_stride =
            bytes_per_pixel << ((6 - pass) >> 1);
        if (display_stride < remaining)
            stride = display_stride;
        else
            stride = remaining;
    }
    const std::size_t step = bytes_per_pixel << ((7 - pass) >> 1);
    for (std::size_t offset = start_offset;; offset += step) {
        std::memcpy(dp + offset, sp + offset, stride);
        if (remaining <= step)
            break;
        remaining -= step;
    }
}

void png_do_read_interlace(L14PngRowInfo* row_info, uint8* row, int pass,
                           uint32 transformations) {
    static const unsigned png_pass_inc[7] = {8, 8, 4, 4, 2, 2, 1};
    if (row_info == nullptr || row == nullptr)
        return;
    const unsigned inc = png_pass_inc[pass];
    const uint32 width = row_info->width;
    const unsigned pixel_depth = row_info->pixel_depth;
    const uint32 final_width = inc * width;
    const bool packswap = (transformations & 0x10000u) != 0;

    if (pixel_depth == 1 || pixel_depth == 2 || pixel_depth == 4) {
        const unsigned per_byte = 8 / pixel_depth;
        const unsigned value_mask = (1u << pixel_depth) - 1;
        for (int32 i = static_cast<int32>(width) - 1; i >= 0; --i) {
            const unsigned src_pos = static_cast<unsigned>(i);
            unsigned shift;
            if (packswap)
                shift = (src_pos % per_byte) * pixel_depth;
            else
                shift = (per_byte - 1 - (src_pos % per_byte)) * pixel_depth;
            const unsigned value =
                (row[src_pos / per_byte] >> shift) & value_mask;
            for (unsigned j = 0; j < inc; ++j) {
                const unsigned dst_pos = src_pos * inc + j;
                unsigned dst_shift;
                if (packswap)
                    dst_shift = (dst_pos % per_byte) * pixel_depth;
                else
                    dst_shift =
                        (per_byte - 1 - (dst_pos % per_byte)) * pixel_depth;
                uint8& byte = row[dst_pos / per_byte];
                byte = static_cast<uint8>(
                    (byte & ~(value_mask << dst_shift)) |
                    (value << dst_shift));
            }
        }
    } else if (width > 0) {
        const std::size_t bytes_per_pixel = pixel_depth >> 3;
        // shortcut: heap-free fixed scratch like the original stack copy
        // (72 bytes there); upgrade to a bounded copy if pixel_depth can
        // exceed 64 bytes per pixel.
        uint8 tmp[72];
        const std::size_t copy_size =
            bytes_per_pixel < sizeof(tmp) ? bytes_per_pixel : sizeof(tmp);
        for (int32 i = static_cast<int32>(width) - 1; i >= 0; --i) {
            std::memcpy(tmp, row + static_cast<std::size_t>(i) * bytes_per_pixel,
                        copy_size);
            for (unsigned j = 0; j < inc; ++j)
                std::memcpy(row + (static_cast<std::size_t>(i) * inc + j) *
                                      bytes_per_pixel,
                            tmp, copy_size);
        }
    }
    row_info->width = final_width;
    row_info->rowbytes =
        pixel_depth >= 8
            ? static_cast<std::size_t>(final_width) * (pixel_depth >> 3)
            : (static_cast<std::size_t>(final_width) * pixel_depth + 7) >> 3;
}

// ---------------------------------------------------------------------------
// Filter rows
// ---------------------------------------------------------------------------

void png_read_filter_row_sub(L14PngRowInfo* row_info, uint8* row,
                             const uint8* /*prev_row*/) {
    const std::size_t bpp = (row_info->pixel_depth + 7) >> 3;
    const std::size_t istop = row_info->rowbytes;
    for (std::size_t i = bpp; i < istop; ++i)
        row[i] = static_cast<uint8>(row[i] + row[i - bpp]);
}

void png_read_filter_row_up(L14PngRowInfo* row_info, uint8* row,
                            const uint8* prev_row) {
    const std::size_t istop = row_info->rowbytes;
    for (std::size_t i = 0; i < istop; ++i)
        row[i] = static_cast<uint8>(row[i] + prev_row[i]);
}

void png_read_filter_row_avg(L14PngRowInfo* row_info, uint8* row,
                             const uint8* prev_row) {
    const std::size_t bpp = (row_info->pixel_depth + 7) >> 3;
    const std::size_t istop = row_info->rowbytes;
    std::size_t i = 0;
    for (; i < bpp && i < istop; ++i)
        row[i] = static_cast<uint8>(row[i] + (prev_row[i] >> 1));
    for (; i < istop; ++i)
        row[i] = static_cast<uint8>(
            row[i] + ((static_cast<unsigned>(row[i - bpp]) + prev_row[i]) >> 1));
}

namespace {
static uint8 paeth_predictor(unsigned a, unsigned b, unsigned c) {
    const int pa = static_cast<int>(b) - static_cast<int>(c);
    const int pb = static_cast<int>(a) - static_cast<int>(c);
    const int pc = pa + pb;
    const unsigned abs_pa = pa < 0 ? static_cast<unsigned>(-pa)
                                   : static_cast<unsigned>(pa);
    const unsigned abs_pb = pb < 0 ? static_cast<unsigned>(-pb)
                                   : static_cast<unsigned>(pb);
    const unsigned abs_pc = pc < 0 ? static_cast<unsigned>(-pc)
                                   : static_cast<unsigned>(pc);
    unsigned predictor = a;
    unsigned best = abs_pa;
    if (abs_pb < best) {
        best = abs_pb;
        predictor = b;
    }
    if (abs_pc < best)
        predictor = c;
    return static_cast<uint8>(predictor);
}
} // namespace

void png_read_filter_row_paeth_1byte_pixel(L14PngRowInfo* row_info, uint8* row,
                                           const uint8* prev_row) {
    const std::size_t istop = row_info->rowbytes;
    if (istop == 0)
        return;
    row[0] = static_cast<uint8>(row[0] + prev_row[0]);
    for (std::size_t i = 1; i < istop; ++i)
        row[i] = static_cast<uint8>(
            row[i] + paeth_predictor(row[i - 1], prev_row[i], prev_row[i - 1]));
}

void png_read_filter_row_paeth_multibyte_pixel(L14PngRowInfo* row_info,
                                               uint8* row,
                                               const uint8* prev_row) {
    const std::size_t bpp = (row_info->pixel_depth + 7) >> 3;
    const std::size_t istop = row_info->rowbytes;
    std::size_t i = 0;
    for (; i < bpp && i < istop; ++i)
        row[i] = static_cast<uint8>(row[i] + prev_row[i]);
    for (; i < istop; ++i)
        row[i] = static_cast<uint8>(
            row[i] +
            paeth_predictor(row[i - bpp], prev_row[i], prev_row[i - bpp]));
}

void png_read_filter_row(L14PngStruct* png_ptr, L14PngRowInfo* row_info,
                         uint8* row, const uint8* prev_row, int filter) {
    if (static_cast<unsigned>(filter - 1) > 3)
        return;
    if (png_ptr->read_filter[0] == nullptr) {
        // png_init_filter_functions inlined in the original.
        png_ptr->read_filter[0] = png_read_filter_row_sub;
        png_ptr->read_filter[1] = png_read_filter_row_up;
        png_ptr->read_filter[2] = png_read_filter_row_avg;
        png_ptr->read_filter[3] =
            ((png_ptr->pixel_depth + 7) & 0x1f8) == 8
                ? png_read_filter_row_paeth_1byte_pixel
                : png_read_filter_row_paeth_multibyte_pixel;
    }
    png_ptr->read_filter[filter - 1](row_info, row, prev_row);
}

// ---------------------------------------------------------------------------
// IDAT data / row start & finish
// ---------------------------------------------------------------------------

void png_read_IDAT_data(L14PngStruct* png_ptr, uint8* output,
                        std::size_t avail_out) {
    uint8 tmp[1024];
    png_ptr->zstream.next_out = output;
    png_ptr->zstream.avail_out = 0;
    std::size_t remaining = output != nullptr ? avail_out : 0;
    for (;;) {
        if (png_ptr->zstream.avail_in == 0) {
            while (png_ptr->idat_size == 0) {
                png_crc_finish(png_ptr, 0);
                png_ptr->idat_size = png_read_chunk_header(png_ptr);
                if (png_ptr->chunk_name != make_chunk_name("IDAT")) {
                    png_error(png_ptr, "Not enough image data");
                    return;
                }
            }
            const uint32 read_size =
                png_ptr->IDAT_read_size < png_ptr->idat_size
                    ? png_ptr->IDAT_read_size
                    : png_ptr->idat_size;
            if (!ensure_read_buffer(png_ptr, read_size)) {
                png_chunk_error(png_ptr, "out of memory");
                return;
            }
            png_read_data(png_ptr, png_ptr->read_buffer, read_size);
            png_calculate_crc(png_ptr, png_ptr->read_buffer, read_size);
            png_ptr->zstream.next_in = png_ptr->read_buffer;
            png_ptr->zstream.avail_in = read_size;
            png_ptr->idat_size -= read_size;
        }
        if (output != nullptr) {
            const std::size_t avail =
                remaining > 0xffffffffu ? 0xffffffffu : remaining;
            png_ptr->zstream.avail_out = static_cast<uint32>(avail);
            remaining -= avail;
        } else {
            png_ptr->zstream.next_out = tmp;
            png_ptr->zstream.avail_out = 1024;
        }
        const int ret = inflate(&png_ptr->zstream, 0);
        remaining += output != nullptr
                         ? png_ptr->zstream.avail_out
                         : (1024 - png_ptr->zstream.avail_out);
        png_ptr->zstream.avail_out = 0;
        if (ret == 0) {
            if (remaining != 0)
                continue;
            return;
        }
        if (ret == 1) {
            png_ptr->zstream.next_out = nullptr;
            png_ptr->mode |= 8;
            png_ptr->flags |= 8;
            if (png_ptr->zstream.avail_in != 0 || png_ptr->idat_size != 0)
                png_chunk_benign_error(png_ptr, "Extra compressed data");
            if (remaining == 0)
                return;
            if (output != nullptr) {
                png_error(png_ptr, "Not enough image data");
            } else {
                png_chunk_benign_error(png_ptr, "Too much image data");
            }
            return;
        }
        png_zstream_error(png_ptr, ret);
        if (output != nullptr)
            png_chunk_error(png_ptr, png_ptr->zstream.msg);
        else
            png_chunk_benign_error(png_ptr, png_ptr->zstream.msg);
        return;
    }
}

void png_read_finish_IDAT(L14PngStruct* png_ptr) {
    if ((png_ptr->flags & 8) == 0) {
        png_read_IDAT_data(png_ptr, nullptr, 0);
        png_ptr->zstream.next_out = nullptr;
        if ((png_ptr->flags & 8) == 0) {
            png_ptr->flags |= 8;
            png_ptr->mode |= 8;
        }
    }
    if (png_ptr->zowner == make_chunk_name("IDAT")) {
        png_ptr->zstream.next_in = nullptr;
        png_ptr->zstream.avail_in = 0;
        png_ptr->zowner = 0;
        png_crc_finish(png_ptr, png_ptr->idat_size);
    }
}

void png_read_finish_row(L14PngStruct* png_ptr) {
    // TERAMATI Adam7 tables from .rodata 0x717374..0x71738f.
    static const uint8 png_pass_start[7] = {0, 4, 0, 2, 0, 1, 0};
    static const uint8 png_pass_ystart[7] = {0, 0, 4, 0, 2, 0, 1};
    static const uint8 png_pass_inc[7] = {8, 8, 4, 4, 2, 2, 1};
    static const uint8 png_pass_yinc[7] = {8, 8, 8, 4, 4, 2, 2};

    ++png_ptr->row_number;
    if (png_ptr->row_number < png_ptr->num_rows)
        return;
    if (png_ptr->interlaced != 0) {
        std::memset(png_ptr->prev_row, 0, png_ptr->rowbytes + 1);
        png_ptr->row_number = 0;
        unsigned pass = static_cast<unsigned>(png_ptr->pass) + 1;
        png_ptr->pass = static_cast<uint8>(pass);
        while (pass <= 6) {
            const uint32 width_span =
                png_ptr->width - 1 + png_pass_inc[pass] - png_pass_start[pass];
            if ((png_ptr->transformations & 2) != 0) {
                png_ptr->iwidth = width_span / png_pass_inc[pass];
                return;
            }
            png_ptr->num_rows =
                (png_ptr->height - 1 + png_pass_yinc[pass] -
                 png_pass_ystart[pass]) /
                png_pass_yinc[pass];
            if (png_ptr->num_rows != 0 && width_span >= png_pass_inc[pass]) {
                png_ptr->iwidth = width_span / png_pass_inc[pass];
                return;
            }
            ++pass;
            png_ptr->pass = static_cast<uint8>(pass);
        }
        if (pass > 6) {
            // fall through to finish IDAT
        }
    }
    png_read_finish_IDAT(png_ptr);
}

void png_read_start_row(L14PngStruct* png_ptr) {
    static const uint8 png_pass_start[7] = {0, 4, 0, 2, 0, 1, 0};
    static const uint8 png_pass_inc[7] = {8, 8, 4, 4, 2, 2, 1};

    png_init_read_transformations(png_ptr);
    if (png_ptr->interlaced != 0) {
        const unsigned pass = png_ptr->pass;
        png_ptr->num_rows = (png_ptr->transformations & 2) != 0
                                ? (png_ptr->height + 7) >> 3
                                : png_ptr->height;
        png_ptr->iwidth = (png_ptr->width + png_pass_inc[pass] - 1 -
                           png_pass_start[pass]) /
                          png_pass_inc[pass];
    } else {
        png_ptr->num_rows = png_ptr->height;
        png_ptr->iwidth = png_ptr->width;
    }

    unsigned max_pixel_depth = png_ptr->pixel_depth;
    if ((png_ptr->transformations & 4) != 0 && png_ptr->bit_depth < 8)
        max_pixel_depth = 8;
    if ((png_ptr->transformations & 0x1000u) != 0) {
        switch (png_ptr->color_type) {
        case 0:
            if (max_pixel_depth < 8)
                max_pixel_depth = 8;
            if (png_ptr->num_trans != 0)
                max_pixel_depth <<= 1;
            break;
        case 2:
            if (png_ptr->num_trans != 0)
                max_pixel_depth = max_pixel_depth * 4 / 3;
            break;
        case 3:
            max_pixel_depth = png_ptr->num_trans != 0 ? 32 : 24;
            break;
        default:
            break;
        }
    }
    if ((png_ptr->transformations & 0x200u) != 0) {
        if ((png_ptr->transformations & 0x1000u) != 0) {
            if (png_ptr->bit_depth < 16)
                max_pixel_depth <<= 1;
        } else {
            png_ptr->transformations &= ~0x200u;
        }
    }
    if ((png_ptr->transformations & 0x8000u) != 0) {
        if (png_ptr->color_type == 2 || png_ptr->color_type == 3)
            max_pixel_depth = max_pixel_depth < 33 ? 32 : 64;
        else if (png_ptr->color_type == 0)
            max_pixel_depth = max_pixel_depth < 9 ? 16 : 32;
    }
    if ((png_ptr->transformations & 0x4000u) != 0) {
        const bool plain = (png_ptr->transformations & 0x8000u) == 0 &&
                           (png_ptr->num_trans == 0 ||
                            (png_ptr->transformations & 0x1000u) == 0) &&
                           png_ptr->color_type != 4;
        if (plain) {
            if (max_pixel_depth <= 8)
                max_pixel_depth = png_ptr->color_type == 6 ? 32 : 24;
            else
                max_pixel_depth = png_ptr->color_type == 6 ? 64 : 48;
        } else {
            max_pixel_depth = max_pixel_depth < 17 ? 32 : 64;
        }
    }
    if ((png_ptr->transformations & 0x100000u) != 0) {
        const unsigned user_depth = static_cast<unsigned>(
            png_ptr->user_transform_depth * png_ptr->user_transform_channels);
        if (user_depth > max_pixel_depth)
            max_pixel_depth = user_depth;
    }
    png_ptr->maximum_pixel_depth = static_cast<uint8>(max_pixel_depth);

    const std::size_t rounded_width = (png_ptr->width + 7) & ~7u;
    const std::size_t row_bytes =
        max_pixel_depth > 7
            ? (max_pixel_depth >> 3) * rounded_width
            : (rounded_width * max_pixel_depth) >> 3;
    // Batch47: +49, bukan +48. Batch43/45/46 A/B
    // case_batch3_png direct0 (4x3 RGBA, depth 32,
    // row_bytes 32): malloc orig 85, rev 84; satu-satunya
    // formula alokasi 84 di jalur ini adalah big_row_buf
    // ini (32+4+48). Konstanta +49 INFERENSI dari selisih
    // 1 byte itu; 18 failure case ini konsisten pola
    // malloc yang sama di skrip-skripnya.
    const std::size_t big_row_buf_size =
        row_bytes + ((max_pixel_depth + 7) >> 3) + 49;
    png_ptr->transformed_pixel_depth = 0;
    if (big_row_buf_size > png_ptr->old_big_row_buf_size) {
        png_free(png_ptr, png_ptr->big_row_buf);
        png_free(png_ptr, png_ptr->big_prev_row);
        png_ptr->big_row_buf = static_cast<uint8*>(
            png_ptr->interlaced != 0
                ? png_calloc(png_ptr, big_row_buf_size)
                : png_malloc(png_ptr, big_row_buf_size));
        png_ptr->big_prev_row =
            static_cast<uint8*>(png_malloc(png_ptr, big_row_buf_size));
        // TERAMATI: prev_row/row_buf are 16-byte aligned, minus 1 (filter
        // byte sits at row_buf[0], pixel data at row_buf+1).
        auto align16_minus1 = [](uint8* p) {
            const auto addr = reinterpret_cast<std::uintptr_t>(p + 32);
            return reinterpret_cast<uint8*>((addr & ~std::uintptr_t(0xf)) - 1);
        };
        png_ptr->prev_row = align16_minus1(png_ptr->big_prev_row);
        png_ptr->row_buf = align16_minus1(png_ptr->big_row_buf);
        png_ptr->old_big_row_buf_size = big_row_buf_size;
    }
    if (png_ptr->rowbytes == static_cast<std::size_t>(-1)) {
        png_error(png_ptr, "Row has too many bytes to allocate");
        return;
    }
    std::memset(png_ptr->prev_row, 0, png_ptr->rowbytes + 1);
    if (png_ptr->read_buffer != nullptr) {
        png_free(png_ptr, png_ptr->read_buffer);
        png_ptr->read_buffer = nullptr;
        png_ptr->read_buffer_size = 0;
    }
    if (png_inflate_claim(png_ptr, make_chunk_name("IDAT")) != 0) {
        png_error(png_ptr, png_ptr->zstream.msg);
        return;
    }
    png_ptr->flags |= 0x40;
}

} // extern "C"
