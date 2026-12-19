// L12_libpng chunk implementation. Behaviour follows the libGTASA.so
// disassembly (libpng 1.6.34 embedded); quirks are preserved and marked.

#include "L12Png.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace {

constexpr int32 kFp1 = 100000; // PNG_FP_1

// sRGB endpoints, TERAMATI rodata tables.
constexpr png_xy kSrgbXy = {64000, 33000, 30000, 60000,
                            15000, 6000,  31270, 32900};
constexpr png_XYZ kSrgbXyz = {41239, 21264, 1933, 35758, 71517,
                              11919, 18048, 7219, 95053};
constexpr int32 kSrgbGamma = 45455;
constexpr uint8 kPngSignature[8] = {137, 80, 78, 71, 13, 10, 26, 10};
constexpr uint8 kD50[12] = {0x00, 0x00, 0xf6, 0xd6, 0x00, 0x01,
                            0x00, 0x00, 0x00, 0x00, 0xd3, 0x2d};

uint32 ReadBe32(const uint8* p) {
    return (uint32(p[0]) << 24) | (uint32(p[1]) << 16) |
           (uint32(p[2]) << 8) | uint32(p[3]);
}

// Inlined png_muldiv as compiled into the colorspace code: returns false on
// overflow (result untouched), true otherwise. c == 0 is treated as overflow
// by callers that check the return; here the original inlined form divides.
bool MuldivInlined(int32* res, int32 a, int32 b, int32 c) {
    if (a == 0 || b == 0) {
        *res = 0;
        return true;
    }
    double r = std::floor(static_cast<double>(a) * b / c + 0.5);
    if (!(r >= -2147483648.0 && r <= 2147483647.0))
        return false;
    *res = static_cast<int32>(r);
    return true;
}

} // namespace

extern "C" {

void png_set_sig_bytes(png_struct_def* png_ptr, int32 num_bytes) {
    if (png_ptr == nullptr)
        return;
    // Quirk TERAMATI: abs via shift/mask idiom; INT_MIN maps to 0.
    uint32 un = num_bytes >= 0 ? static_cast<uint32>(num_bytes)
                               : 0u - static_cast<uint32>(num_bytes);
    int32 n = num_bytes == std::numeric_limits<int32>::min()
                  ? 0
                  : static_cast<int32>(un);
    if (n >= 9)
        png_error(png_ptr, "Too many bytes for PNG signature");
    png_ptr->sig_bytes = static_cast<uint8>(n);
}

int32 png_sig_cmp(const uint8* sig, size_t start, size_t num_to_check) {
    if (num_to_check > 8)
        num_to_check = 8;
    if (num_to_check == 0 || start > 7)
        return -1;
    if (num_to_check > 8 - start)
        num_to_check = 8 - start;
    return std::memcmp(sig + start, kPngSignature + start, num_to_check);
}

void* png_zalloc(void* png_ptr, uint32 items, uint32 size) {
    if (png_ptr == nullptr)
        return nullptr;
    if (items != 0 &&
        std::numeric_limits<size_t>::max() / items < size) {
        png_warning(static_cast<png_struct_def*>(png_ptr),
                    "Potential overflow in png_zalloc()");
        return nullptr;
    }
    return png_malloc_warn(static_cast<png_struct_def*>(png_ptr),
                           static_cast<size_t>(items) * size);
}

void png_zfree(void* png_ptr, void* ptr) {
    png_free(static_cast<png_struct_def*>(png_ptr), ptr);
}

void png_reset_crc(png_struct_def* png_ptr) {
    png_ptr->crc = static_cast<uint32>(crc32(0, nullptr, 0));
}

void png_calculate_crc(png_struct_def* png_ptr, const uint8* ptr,
                       size_t length) {
    if (length == 0)
        return;
    bool critical = (png_ptr->chunk_name[0] & 0x20) == 0;
    bool calculate = critical ? (png_ptr->flags & 0x800) == 0
                              : (png_ptr->flags & 0x300) != 0x300;
    if (!calculate)
        return;
    while (length > 0) {
        uint32 safe = static_cast<uint32>(length);
        if (safe == 0)
            safe = 0xffffffffu;
        png_ptr->crc = static_cast<uint32>(crc32(png_ptr->crc, ptr, safe));
        ptr += safe;
        length -= safe;
    }
}

int32 png_user_version_check(png_struct_def* png_ptr,
                             const char* user_png_ver) {
    static const char kLibpngVer[] = "1.6.34";
    if (user_png_ver == nullptr) {
        png_ptr->flags |= 0x20000;
    } else {
        int32 dots = 0;
        for (int32 i = 0;; ++i) {
            if (user_png_ver[i] != kLibpngVer[i])
                png_ptr->flags |= 0x20000;
            if (user_png_ver[i] == '.')
                ++dots;
            if (dots > 1 || i == 6 || user_png_ver[i] == '\0')
                break;
        }
    }
    if (png_ptr->flags & 0x20000) {
        char buffer[128];
        size_t pos = png_safecat(buffer, sizeof(buffer), 0,
                                 "Application built with libpng-");
        pos = png_safecat(buffer, sizeof(buffer), pos,
                          user_png_ver != nullptr ? user_png_ver : "");
        pos = png_safecat(buffer, sizeof(buffer), pos,
                          " but running with ");
        png_safecat(buffer, sizeof(buffer), pos, kLibpngVer);
        png_warning(png_ptr, buffer);
        return 0;
    }
    return 1;
}

png_struct_def* png_create_png_struct(const char* user_png_ver,
                                      void* error_ptr,
                                      png_error_fn error_fn,
                                      png_error_fn warning_fn,
                                      void* mem_ptr,
                                      png_malloc_ptr malloc_fn,
                                      png_free_ptr free_fn) {
    png_struct_def tmp;
    std::memset(&tmp, 0, sizeof(tmp));
    tmp.user_width_max = 1000000;
    tmp.user_height_max = 1000000;
    tmp.user_chunk_cache_max = 1000;
    tmp.user_chunk_malloc_max = 8000000;
    png_set_mem_fn(&tmp, mem_ptr, malloc_fn, free_fn);
    png_set_error_fn(&tmp, error_ptr, error_fn, warning_fn);

    std::jmp_buf local_jmp;
    if (setjmp(local_jmp) != 0)
        return nullptr;
    tmp.jmp_buf_ptr = &local_jmp;
    tmp.jmp_buf_size = 0; // quirk TERAMATI
    tmp.longjmp_fn = &std::longjmp;

    if (png_user_version_check(&tmp, user_png_ver) == 0)
        return nullptr;

    auto* png_ptr = static_cast<png_struct_def*>(
        png_malloc_warn(&tmp, sizeof(png_struct_def)));
    if (png_ptr == nullptr)
        return nullptr;

    tmp.zstream.zalloc = &png_zalloc;
    tmp.zstream.zfree = &png_zfree;
    tmp.zstream.opaque = png_ptr;
    tmp.longjmp_fn = nullptr;
    tmp.jmp_buf_ptr = nullptr;
    tmp.jmp_buf_size = 0;
    std::memcpy(png_ptr, &tmp, sizeof(tmp));
    return png_ptr;
}

png_info_def* png_create_info_struct(png_struct_def* png_ptr) {
    if (png_ptr == nullptr)
        return nullptr;
    auto* info_ptr = static_cast<png_info_def*>(
        png_malloc_base(png_ptr, sizeof(png_info_def)));
    if (info_ptr != nullptr)
        std::memset(info_ptr, 0, sizeof(png_info_def));
    return info_ptr;
}

void png_destroy_info_struct(png_struct_def* png_ptr,
                             png_info_def** info_ptr_ptr) {
    if (png_ptr == nullptr || info_ptr_ptr == nullptr ||
        *info_ptr_ptr == nullptr)
        return;
    png_info_def* info_ptr = *info_ptr_ptr;
    *info_ptr_ptr = nullptr;
    png_free_data(png_ptr, info_ptr, 0xffff, -1);
    std::memset(info_ptr, 0, sizeof(png_info_def));
    png_free(png_ptr, info_ptr);
}

// PNG_FREE_* bits and PNG_INFO_* bits as decoded; free_me is re-read before
// every check in the original, so that is preserved.
void png_free_data(png_struct_def* png_ptr, png_info_def* info_ptr,
                   uint32 free_mask, int32 num) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    auto want = [&](uint32 bit) {
        return (free_mask & info_ptr->free_me & bit) != 0;
    };

    if (want(0x4000) && info_ptr->text != nullptr) { // TEXT
        if (num == -1) {
            for (int32 i = 0; i < info_ptr->num_text; ++i)
                png_free(png_ptr, info_ptr->text[i].key);
            png_free(png_ptr, info_ptr->text);
            info_ptr->text = nullptr;
            info_ptr->num_text = 0;
            info_ptr->max_text = 0;
        } else {
            // Quirk TERAMATI: only the key is freed, no bounds check.
            png_free(png_ptr, info_ptr->text[num].key);
            info_ptr->text[num].key = nullptr;
        }
    }
    if (want(0x2000)) { // TRNS
        info_ptr->valid &= ~0x10u;
        png_free(png_ptr, info_ptr->trans_alpha);
        info_ptr->trans_alpha = nullptr;
        info_ptr->num_trans = 0;
    }
    if (want(0x0100)) { // SCAL
        png_free(png_ptr, info_ptr->scal_s_width);
        png_free(png_ptr, info_ptr->scal_s_height);
        info_ptr->scal_s_width = nullptr;
        info_ptr->scal_s_height = nullptr;
        info_ptr->valid &= ~0x4000u;
    }
    if (want(0x0080)) { // PCAL
        png_free(png_ptr, info_ptr->pcal_purpose);
        png_free(png_ptr, info_ptr->pcal_units);
        if (info_ptr->pcal_params != nullptr) {
            for (int32 i = 0; i < info_ptr->pcal_nparams; ++i)
                png_free(png_ptr, info_ptr->pcal_params[i]);
            png_free(png_ptr, info_ptr->pcal_params);
        }
        info_ptr->pcal_purpose = nullptr;
        info_ptr->pcal_units = nullptr;
        info_ptr->pcal_params = nullptr;
        info_ptr->valid &= ~0x400u;
    }
    if (want(0x0010)) { // ICCP (iccp_proflen deliberately not cleared)
        png_free(png_ptr, info_ptr->iccp_name);
        png_free(png_ptr, info_ptr->iccp_profile);
        info_ptr->iccp_name = nullptr;
        info_ptr->iccp_profile = nullptr;
        info_ptr->valid &= ~0x1000u;
    }
    if (want(0x0020) && info_ptr->splt_palettes != nullptr) { // SPLT
        if (num == -1) {
            for (int32 i = 0; i < info_ptr->splt_palettes_num; ++i) {
                png_free(png_ptr, info_ptr->splt_palettes[i].name);
                png_free(png_ptr, info_ptr->splt_palettes[i].entries);
            }
            png_free(png_ptr, info_ptr->splt_palettes);
            info_ptr->splt_palettes = nullptr;
            info_ptr->splt_palettes_num = 0;
            info_ptr->valid &= ~0x2000u;
        } else {
            png_free(png_ptr, info_ptr->splt_palettes[num].name);
            png_free(png_ptr, info_ptr->splt_palettes[num].entries);
            info_ptr->splt_palettes[num].name = nullptr;
            info_ptr->splt_palettes[num].entries = nullptr;
        }
    }
    if (want(0x0200) && info_ptr->unknown_chunks != nullptr) { // UNKNOWN
        if (num == -1) {
            for (int32 i = 0; i < info_ptr->unknown_chunks_num; ++i)
                png_free(png_ptr, info_ptr->unknown_chunks[i].data);
            png_free(png_ptr, info_ptr->unknown_chunks);
            info_ptr->unknown_chunks = nullptr;
            info_ptr->unknown_chunks_num = 0;
        } else {
            png_free(png_ptr, info_ptr->unknown_chunks[num].data);
            info_ptr->unknown_chunks[num].data = nullptr;
        }
    }
    if (want(0x8000)) { // EXIF
        if (info_ptr->eXIf_buf != nullptr) {
            png_free(png_ptr, info_ptr->eXIf_buf);
            info_ptr->eXIf_buf = nullptr;
        }
        if (info_ptr->exif != nullptr) {
            png_free(png_ptr, info_ptr->exif);
            info_ptr->exif = nullptr;
        }
        info_ptr->valid &= ~0x10000u;
    }
    if (want(0x0008)) { // HIST
        png_free(png_ptr, info_ptr->hist);
        info_ptr->hist = nullptr;
        info_ptr->valid &= ~0x40u;
    }
    if (want(0x1000)) { // PLTE
        png_free(png_ptr, info_ptr->palette);
        info_ptr->palette = nullptr;
        info_ptr->num_palette = 0;
        info_ptr->valid &= ~0x8u;
    }
    if (want(0x0040)) { // ROWS
        if (info_ptr->row_pointers != nullptr) {
            for (uint32 i = 0; i < info_ptr->height; ++i)
                png_free(png_ptr, info_ptr->row_pointers[i]);
            png_free(png_ptr, info_ptr->row_pointers);
            info_ptr->row_pointers = nullptr;
        }
        info_ptr->valid &= ~0x8000u;
    }

    info_ptr->free_me &= ~(num == -1 ? free_mask : (free_mask & ~0x4220u));
}

void png_info_init_3(png_info_def** info_ptr_ptr, size_t png_info_struct_size) {
    if (*info_ptr_ptr == nullptr)
        return;
    if (png_info_struct_size <= sizeof(png_info_def) - 1) {
        png_info_def* old = *info_ptr_ptr;
        *info_ptr_ptr = nullptr;
        std::free(old); // quirk TERAMATI: libc free, not png_free
        auto* fresh = static_cast<png_info_def*>(
            png_malloc_base(nullptr, sizeof(png_info_def)));
        if (fresh == nullptr)
            return;
        *info_ptr_ptr = fresh;
    }
    std::memset(*info_ptr_ptr, 0, sizeof(png_info_def));
}

void png_data_freer(png_struct_def* png_ptr, png_info_def* info_ptr,
                    int32 freer, uint32 mask) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    if (freer == 1) // PNG_DESTROY_WILL_FREE_DATA
        info_ptr->free_me |= mask;
    else if (freer == 2) // PNG_USER_WILL_FREE_DATA
        info_ptr->free_me &= ~mask;
    else
        png_error(png_ptr, "Unknown freer parameter in png_data_freer");
}

void* png_get_io_ptr(png_struct_def* png_ptr) {
    return png_ptr != nullptr ? png_ptr->io_ptr : nullptr;
}

void png_init_io(png_struct_def* png_ptr, void* fp) {
    if (png_ptr != nullptr)
        png_ptr->io_ptr = fp;
}

void png_save_int_32(uint8* buf, int32 i) {
    png_save_uint_32(buf, static_cast<uint32>(i));
}

int32 png_convert_to_rfc1123_buffer(char* buffer,
                                    const png_time* ptime) {
    // Disasm 0x28C0E8: cbz x0=buffer; ptime di x1. (month-1)
    // dan (day-1) dibandingkan unsigned 8-bit, jadi 0 -> 255
    // dan ditolak.
    if (buffer == nullptr)
        return 0;
    if ((ptime->year >> 4) > 624 ||
        static_cast<uint8>(ptime->month - 1) > 11 ||
        static_cast<uint8>(ptime->day - 1) > 30 || ptime->hour > 23 ||
        ptime->minute > 59 || ptime->second > 60)
        return 0;
    static const char kMonths[] = "Jan\0Feb\0Mar\0Apr\0May\0Jun\0"
                                  "Jul\0Aug\0Sep\0Oct\0Nov\0Dec\0";
    char tmp[5];
    size_t pos = 0;
    auto append_number = [&](int32 format, int32 value) {
        const char* s = png_format_number(tmp, tmp + sizeof(tmp), format, value);
        pos = png_safecat(buffer, 29, pos, s);
    };
    auto append_space = [&]() {
        if (pos <= 27) {
            buffer[pos] = ' ';
            ++pos;
        }
    };
    append_number(1, ptime->day);
    append_space();
    pos = png_safecat(buffer, 29, pos, kMonths + (ptime->month - 1) * 4);
    append_space();
    append_number(1, ptime->year);
    append_space();
    append_number(2, ptime->hour);
    pos = png_safecat(buffer, 29, pos, ":");
    append_number(2, ptime->minute);
    pos = png_safecat(buffer, 29, pos, ":");
    append_number(2, ptime->second);
    png_safecat(buffer, 29, pos, " +0000");
    return 1;
}

const char* png_convert_to_rfc1123(png_struct_def* png_ptr,
                                   const png_time* ptime) {
    if (png_ptr == nullptr)
        return nullptr;
    if (png_convert_to_rfc1123_buffer(png_ptr->time_buffer, ptime) == 0) {
        png_warning(png_ptr, "Ignoring invalid time value");
        return nullptr;
    }
    return png_ptr->time_buffer;
}

const char* png_get_copyright(png_struct_def*) {
    return "\nlibpng version 1.6.34 - September 29, 2017\n"
           "Copyright (c) 1998-2002,2004,2006-2017 Glenn Randers-Pehrson\n"
           "Copyright (c) 1996-1997 Andreas Dilger\n"
           "Copyright (c) 1995-1996 Guy Eric Schalnat, Group 42, Inc.\n";
}

const char* png_get_libpng_ver(png_struct_def*) { return "1.6.34"; }
const char* png_get_header_ver(png_struct_def*) { return "1.6.34"; }

const char* png_get_header_version(png_struct_def*) {
    return " libpng version 1.6.34 - September 29, 2017\n\n";
}

void png_build_grayscale_palette(int32 bit_depth, png_color* palette) {
    if (palette == nullptr)
        return;
    if (bit_depth != 1 && bit_depth != 2 && bit_depth != 4 && bit_depth != 8)
        return;
    int32 num = 1 << bit_depth;
    int32 step = 255 / (num - 1);
    for (int32 i = 0; i < num; ++i) {
        uint8 v = static_cast<uint8>(i * step);
        palette[i].red = v;
        palette[i].green = v;
        palette[i].blue = v;
    }
}

int32 png_handle_as_unknown(png_struct_def* png_ptr,
                            const uint8* chunk_name) {
    if (png_ptr == nullptr || png_ptr->chunk_list == nullptr)
        return 0;
    uint32 name;
    std::memcpy(&name, chunk_name, 4);
    for (int32 i = png_ptr->num_chunk_list - 1; i >= 0; --i) {
        const uint8* entry = png_ptr->chunk_list + i * 5;
        uint32 entry_name;
        std::memcpy(&entry_name, entry, 4);
        if (entry_name == name)
            return entry[4];
    }
    return 0;
}

int32 png_chunk_unknown_handling(png_struct_def* png_ptr, uint32 chunk_name) {
    uint8 name[4] = {static_cast<uint8>(chunk_name >> 24),
                     static_cast<uint8>(chunk_name >> 16),
                     static_cast<uint8>(chunk_name >> 8),
                     static_cast<uint8>(chunk_name)};
    return png_handle_as_unknown(png_ptr, name);
}

int32 png_reset_zstream(png_struct_def* png_ptr) {
    if (png_ptr == nullptr)
        return -2;
    return inflateReset(&png_ptr->zstream);
}

uint32 png_access_version_number() { return 10634; }

void png_zstream_error(png_struct_def* png_ptr, int32 err) {
    if (png_ptr->zstream.msg != nullptr)
        return;
    static const char* const kMessages[10] = {
        "unexpected zlib return",   // -7
        "unsupported zlib version", // -6
        "truncated",                // -5
        "insufficient memory",      // -4
        "damaged LZ stream",        // -3
        "bad parameters to zlib",   // -2
        "zlib IO error",            // -1
        "unexpected zlib return code", // 0
        "unexpected end of LZ stream", // 1
        "missing LZ dictionary",    // 2
    };
    uint32 idx = static_cast<uint32>(err + 7);
    png_ptr->zstream.msg = const_cast<char*>(
        idx <= 9 ? kMessages[idx] : "unexpected zlib return code");
}


void png_colorspace_set_gamma(png_struct_def* png_ptr,
                              png_colorspace* colorspace, int32 gamma) {
    if (static_cast<uint32>(gamma - 16) >= 625000001u) {
        colorspace->flags |= 0x8000;
        png_chunk_report(png_ptr, "gamma value out of range", 1);
        return;
    }
    if ((png_ptr->mode & 0x8000) && (colorspace->flags & 0x8)) {
        colorspace->flags |= 0x8000;
        png_chunk_report(png_ptr, "duplicate", 1);
        return;
    }
    if (colorspace->flags & 0x8000)
        return;
    if ((colorspace->flags & 0x1) && colorspace->gamma != 0) {
        int32 gtest;
        bool ok = MuldivInlined(&gtest, colorspace->gamma, kFp1, gamma);
        if (!ok || gtest < 95000 || gtest > 105000) {
            if (colorspace->flags & 0x20) {
                png_chunk_report(png_ptr,
                                 "gamma value does not match sRGB", 2);
                return;
            }
            png_chunk_report(png_ptr,
                             "gamma value does not match libpng estimate", 0);
        }
    }
    colorspace->gamma = gamma;
    colorspace->flags |= 0x9;
}

void png_colorspace_sync_info(png_struct_def* png_ptr,
                              png_info_def* info_ptr) {
    uint16 flags = info_ptr->colorspace.flags;
    if (flags & 0x8000) {
        info_ptr->valid &= ~0x1805u;
        png_free_data(png_ptr, info_ptr, 0x10, -1);
        return;
    }
    if (flags & 0x80)
        info_ptr->valid |= 0x800;
    else
        info_ptr->valid &= ~0x800u;
    if (flags & 0x2)
        info_ptr->valid |= 0x4;
    else
        info_ptr->valid &= ~0x4u;
    if (flags & 0x1)
        info_ptr->valid |= 0x1;
    else
        info_ptr->valid &= ~0x1u;
}

void png_colorspace_sync(png_struct_def* png_ptr, png_info_def* info_ptr) {
    if (info_ptr == nullptr)
        return;
    info_ptr->colorspace = png_ptr->colorspace;
    png_colorspace_sync_info(png_ptr, info_ptr);
}

int32 png_colorspace_endpoints_match(const png_xy* xy1, const png_xy* xy2,
                                     int32 delta) {
    // Check order TERAMATI: white first, then red, green, blue.
    const int32 a[8] = {xy1->x_white, xy1->y_white, xy1->x_red, xy1->y_red,
                        xy1->x_green, xy1->y_green, xy1->x_blue, xy1->y_blue};
    const int32 b[8] = {xy2->x_white, xy2->y_white, xy2->x_red, xy2->y_red,
                        xy2->x_green, xy2->y_green, xy2->x_blue, xy2->y_blue};
    for (int i = 0; i < 8; ++i) {
        int32 diff = a[i] - b[i]; // signed overflow quirk preserved as-is
        if (diff > delta || diff < -delta)
            return 0;
    }
    return 1;
}

int32 png_xy_from_XYZ(png_xy* xy, const png_XYZ* XYZ) {
    const int32 primaries[3][3] = {
        {XYZ->red_X, XYZ->red_Y, XYZ->red_Z},
        {XYZ->green_X, XYZ->green_Y, XYZ->green_Z},
        {XYZ->blue_X, XYZ->blue_Y, XYZ->blue_Z},
    };
    int32 sums[3];
    int32* out[6] = {&xy->x_red, &xy->y_red, &xy->x_green,
                     &xy->y_green, &xy->x_blue, &xy->y_blue};
    for (int i = 0; i < 3; ++i) {
        sums[i] = primaries[i][0] + primaries[i][1] + primaries[i][2];
        if (sums[i] == 0)
            return 1;
        for (int j = 0; j < 2; ++j) {
            if (!MuldivInlined(out[i * 2 + j], primaries[i][j], kFp1,
                               sums[i]))
                return 1;
        }
    }
    int32 x_white_sum = XYZ->red_X + XYZ->green_X + XYZ->blue_X;
    int32 y_white_sum = XYZ->red_Y + XYZ->green_Y + XYZ->blue_Y;
    int32 total = sums[0] + sums[1] + sums[2];
    if (total == 0)
        return 1;
    if (!MuldivInlined(&xy->x_white, x_white_sum, kFp1, total))
        return 1;
    if (y_white_sum == 0) {
        xy->y_white = 0;
        return 0;
    }
    if (!MuldivInlined(&xy->y_white, y_white_sum, kFp1, total))
        return 1;
    return 0;
}

int32 png_colorspace_check_xy(png_XYZ* XYZ, const png_xy* xy) {
    if (static_cast<uint32>(xy->x_red) > 100000 ||
        static_cast<uint32>(xy->x_green) > 100000 ||
        static_cast<uint32>(xy->x_blue) > 100000 ||
        static_cast<uint32>(xy->x_white) > 100000)
        return 1;
    if (xy->y_red < 0 || xy->y_red > 100000 - xy->x_red ||
        xy->y_green < 0 || xy->y_green > 100000 - xy->x_green ||
        xy->y_blue < 0 || xy->y_blue > 100000 - xy->x_blue ||
        xy->y_white < 5 || xy->y_white > 100000 - xy->x_white)
        return 1;

    int32 d1, d2, d3, d4, d5, d6;
    if (!MuldivInlined(&d1, xy->x_green - xy->x_blue, xy->y_red - xy->y_blue, 7) ||
        !MuldivInlined(&d2, xy->x_red - xy->x_blue, xy->y_green - xy->y_blue, 7) ||
        !MuldivInlined(&d3, xy->x_green - xy->x_blue, xy->y_white - xy->y_blue, 7) ||
        !MuldivInlined(&d4, xy->y_green - xy->y_blue, xy->x_white - xy->x_blue, 7))
        return 2;
    int32 denom = d3 - d4;
    if (denom == 0)
        return 1;
    int32 w16 = d1 - d2;
    if (w16 == 0)
        return 1;
    int32 red;
    if (!MuldivInlined(&red, xy->y_white, w16, denom) || red <= xy->y_white)
        return 1;
    if (!MuldivInlined(&d5, xy->y_red - xy->y_blue, xy->x_white - xy->x_blue, 7) ||
        !MuldivInlined(&d6, xy->x_red - xy->x_blue, xy->y_white - xy->y_blue, 7))
        return 2;
    int32 gden = d5 - d6;
    if (gden == 0)
        return 1;
    int32 green;
    if (!MuldivInlined(&green, xy->y_white, w16, gden) ||
        green <= xy->y_white)
        return 1;

    auto reciprocal_term = [](int32 y) -> int32 {
        double r = std::floor(1e10 / y + 0.5);
        if (!(r >= -2147483648.0 && r <= 2147483647.0))
            return 0;
        return static_cast<int32>(r);
    };
    int32 blue_sum = reciprocal_term(xy->y_white) - reciprocal_term(red) -
                     reciprocal_term(green);
    if (blue_sum < 1)
        return 1;

    png_XYZ result;
    if (!MuldivInlined(&result.red_X, xy->x_red, kFp1, red) ||
        !MuldivInlined(&result.red_Y, xy->y_red, kFp1, red) ||
        !MuldivInlined(&result.red_Z, 100000 - xy->x_red - xy->y_red, kFp1,
                       red) ||
        !MuldivInlined(&result.green_X, xy->x_green, kFp1, green) ||
        !MuldivInlined(&result.green_Y, xy->y_green, kFp1, green) ||
        !MuldivInlined(&result.green_Z, 100000 - xy->x_green - xy->y_green,
                       kFp1, green))
        return 1;
    auto blue_term = [&](int32 v, int32* out) {
        double r = std::floor(static_cast<double>(v) * blue_sum / 100000 + 0.5);
        if (!(r >= -2147483648.0 && r <= 2147483647.0))
            return false;
        *out = static_cast<int32>(r);
        return true;
    };
    if (!blue_term(xy->x_blue, &result.blue_X) ||
        !blue_term(xy->y_blue, &result.blue_Y) ||
        !blue_term(100000 - xy->x_blue - xy->y_blue, &result.blue_Z))
        return 1;

    png_xy xy2;
    int32 r = png_xy_from_XYZ(&xy2, &result);
    if (r != 0)
        return r;
    if (!png_colorspace_endpoints_match(xy, &xy2, 5))
        return 1;
    *XYZ = result;
    return 0;
}

// Shared tail of set_chromaticities / set_endpoints (TERAMATI identical).
static int32 ColorspaceSetEndpointsTail(png_struct_def* png_ptr,
                                png_colorspace* colorspace, const png_xy* xy,
                                const png_XYZ* XYZ, int32 check) {
    if (colorspace->flags & 0x8000)
        return 0;
    if (check <= 1 && (colorspace->flags & 0x2)) {
        if (!png_colorspace_endpoints_match(xy, &colorspace->end_points_xy,
                                            100)) {
            colorspace->flags |= 0x8000;
            png_benign_error(png_ptr, "inconsistent chromaticities");
            return 0;
        }
        if (check == 0)
            return 1;
    }
    colorspace->end_points_xy = *xy;
    colorspace->end_points_XYZ = *XYZ;
    colorspace->flags |= 0x2;
    if (png_colorspace_endpoints_match(xy, &kSrgbXy, 1000))
        colorspace->flags |= 0x40;
    else
        colorspace->flags &= ~0x40;
    return 2;
}

int32 png_colorspace_set_chromaticities(png_struct_def* png_ptr,
                                        png_colorspace* colorspace,
                                        const png_xy* xy, int32 check) {
    png_XYZ XYZ;
    int32 r = png_colorspace_check_xy(&XYZ, xy);
    if (r == 1) {
        colorspace->flags |= 0x8000;
        png_benign_error(png_ptr, "invalid chromaticities");
        return 0;
    }
    if (r != 0) {
        colorspace->flags |= 0x8000;
        png_error(png_ptr, "internal error checking chromaticities");
        return 0;
    }
    return ColorspaceSetEndpointsTail(png_ptr, colorspace, xy, &XYZ, check);
}

int32 png_colorspace_set_endpoints(png_struct_def* png_ptr,
                                   png_colorspace* colorspace,
                                   const png_XYZ* XYZ_in, int32 check) {
    png_XYZ XYZ = *XYZ_in;
    int32* fields[9] = {&XYZ.red_X, &XYZ.red_Y, &XYZ.red_Z,
                        &XYZ.green_X, &XYZ.green_Y, &XYZ.green_Z,
                        &XYZ.blue_X, &XYZ.blue_Y, &XYZ.blue_Z};
    bool invalid = false;
    for (int32* f : fields)
        if (*f < 0)
            invalid = true;
    int64 total_y = static_cast<int64>(XYZ.red_Y) + XYZ.green_Y + XYZ.blue_Y;
    if (total_y > std::numeric_limits<int32>::max() || total_y == 0)
        invalid = true;
    if (!invalid && total_y != kFp1) {
        for (int32* f : fields) {
            if (!MuldivInlined(f, *f, kFp1, static_cast<int32>(total_y))) {
                invalid = true;
                break;
            }
        }
    }
    png_xy xy;
    if (!invalid) {
        int32 r = png_xy_from_XYZ(&xy, &XYZ);
        if (r == 1)
            invalid = true;
        else if (r != 0) {
            colorspace->flags |= 0x8000;
            png_error(png_ptr, "internal error checking chromaticities");
            return 0;
        }
    }
    if (!invalid) {
        png_XYZ XYZ2;
        int32 r = png_colorspace_check_xy(&XYZ2, &xy);
        if (r == 1)
            invalid = true;
        else if (r != 0) {
            colorspace->flags |= 0x8000;
            png_error(png_ptr, "internal error checking chromaticities");
            return 0;
        }
    }
    if (invalid) {
        colorspace->flags |= 0x8000;
        png_benign_error(png_ptr, "invalid end points");
        return 0;
    }
    return ColorspaceSetEndpointsTail(png_ptr, colorspace, &xy, &XYZ, check);
}

void png_icc_profile_error(png_struct_def* png_ptr,
                           png_colorspace* colorspace, const char* name,
                           int64 value, const char* errmsg) {
    if (colorspace != nullptr)
        colorspace->flags |= 0x8000;
    char buffer[0xc4];
    size_t pos = png_safecat(buffer, sizeof(buffer), 0, "profile '");
    pos = png_safecat(buffer, pos + 79, pos, name);
    pos = png_safecat(buffer, sizeof(buffer), pos, "': ");
    uint32 v = static_cast<uint32>(value);
    uint8 bytes[4] = {static_cast<uint8>(v >> 24), static_cast<uint8>(v >> 16),
                      static_cast<uint8>(v >> 8), static_cast<uint8>(v)};
    bool printable = true;
    for (uint8 c : bytes) {
        bool ok = static_cast<uint32>((c & 0xdf) - 'A') < 26 || c == ' ' ||
                  static_cast<uint32>(c - '0') <= 9;
        if (!ok)
            printable = false;
    }
    if (printable) {
        // Quirk TERAMATI: written directly without bounds check.
        buffer[pos] = '\'';
        for (int i = 0; i < 4; ++i) {
            uint8 c = bytes[i];
            buffer[pos + 1 + i] =
                static_cast<char>(c - 0x20 >= 0x5f ? '?' : c);
        }
        buffer[pos + 5] = '\'';
        buffer[pos + 6] = ':';
        buffer[pos + 7] = ' ';
        pos += 8;
        buffer[pos] = '\0';
    } else {
        char tmp[24];
        const char* s = png_format_number(tmp, tmp + sizeof(tmp), 3,
                                          static_cast<int32>(v));
        pos = png_safecat(buffer, sizeof(buffer), pos, s);
        pos = png_safecat(buffer, sizeof(buffer), pos, "h: ");
    }
    png_safecat(buffer, sizeof(buffer), pos, errmsg);
    png_chunk_report(png_ptr, buffer, colorspace != nullptr ? 2 : 1);
}

int32 png_colorspace_set_sRGB(png_struct_def* png_ptr,
                              png_colorspace* colorspace, int32 intent) {
    if (colorspace->flags & 0x8000)
        return 0;
    if (static_cast<uint32>(intent) >= 4) {
        png_icc_profile_error(png_ptr, colorspace, "sRGB", intent,
                              "invalid sRGB rendering intent");
        return 0;
    }
    if ((colorspace->flags & 0x4) &&
        colorspace->rendering_intent != intent) {
        png_icc_profile_error(png_ptr, colorspace, "sRGB", intent,
                              "inconsistent rendering intents");
        return 0;
    }
    if (colorspace->flags & 0x20) {
        png_benign_error(png_ptr, "duplicate sRGB information ignored");
        return 0;
    }
    if ((colorspace->flags & 0x2) &&
        !png_colorspace_endpoints_match(&kSrgbXy, &colorspace->end_points_xy,
                                        100))
        png_chunk_report(png_ptr, "cHRM chunk does not match sRGB", 2);
    if (colorspace->flags & 0x1) {
        int32 gtest;
        bool ok = colorspace->gamma != 0 &&
                  MuldivInlined(&gtest, colorspace->gamma, kFp1, kSrgbGamma);
        if (!ok || gtest < 95000 || gtest > 105000)
            png_chunk_report(png_ptr, "gamma value does not match sRGB", 2);
    }
    colorspace->gamma = kSrgbGamma;
    colorspace->end_points_xy = kSrgbXy;
    colorspace->end_points_XYZ = kSrgbXyz;
    colorspace->rendering_intent = static_cast<uint16>(intent);
    colorspace->flags |= 0xe7;
    return 1;
}

int32 png_icc_check_length(png_struct_def* png_ptr,
                           png_colorspace* colorspace, const char* name,
                           uint32 length) {
    if (length <= 131) {
        png_icc_profile_error(png_ptr, colorspace, name, length, "too short");
        return 0;
    }
    if (png_ptr->user_chunk_malloc_max != 0 &&
        png_ptr->user_chunk_malloc_max < length) {
        png_icc_profile_error(png_ptr, colorspace, name, length,
                              "exceeds application limits");
        return 0;
    }
    return 1;
}

int32 png_icc_check_header(png_struct_def* png_ptr,
                           png_colorspace* colorspace, const char* name,
                           uint32 length, const uint8* profile,
                           int32 color_type) {
    uint32 field = ReadBe32(profile);
    if (field != length) {
        png_icc_profile_error(png_ptr, colorspace, name, field,
                              "length does not match profile");
        return 0;
    }
    if ((length & 3) && profile[8] >= 4) {
        png_icc_profile_error(png_ptr, colorspace, name, length,
                              "invalid length");
        return 0;
    }
    uint32 tag_count = ReadBe32(profile + 128);
    if (tag_count > 0x1555554au || 132 + 12ull * tag_count > length) {
        png_icc_profile_error(png_ptr, colorspace, name, tag_count,
                              "tag count too large");
        return 0;
    }
    uint32 intent = ReadBe32(profile + 64);
    if (intent >= 0xffff) {
        png_icc_profile_error(png_ptr, colorspace, name, intent,
                              "invalid rendering intent");
        return 0;
    }
    if (intent >= 4)
        png_icc_profile_error(png_ptr, nullptr, name, intent,
                              "intent outside defined range");
    if (ReadBe32(profile + 36) != 0x61637370u) { // 'acsp'
        png_icc_profile_error(png_ptr, colorspace, name,
                              ReadBe32(profile + 36), "invalid signature");
        return 0;
    }
    if (std::memcmp(profile + 68, kD50, 12) != 0)
        png_icc_profile_error(png_ptr, nullptr, name, 0,
                              "PCS illuminant is not D50");
    uint32 space = ReadBe32(profile + 16);
    if (space == 0x47524159u) { // 'GRAY'
        if (color_type & 2) {
            png_icc_profile_error(png_ptr, colorspace, name, space,
                                  "Gray color space not permitted on RGB PNG");
            return 0;
        }
    } else if (space == 0x52474220u) { // 'RGB '
        if (!(color_type & 2)) {
            png_icc_profile_error(
                png_ptr, colorspace, name, space,
                "RGB color space not permitted on grayscale PNG");
            return 0;
        }
    } else {
        png_icc_profile_error(png_ptr, colorspace, name, space,
                              "invalid ICC profile color space");
        return 0;
    }
    uint32 cls = ReadBe32(profile + 12);
    if (cls == 0x61627374u) { // 'abst'
        png_icc_profile_error(png_ptr, colorspace, name, cls,
                              "invalid embedded Abstract ICC profile");
        return 0;
    }
    if (cls == 0x6c696e6bu) { // 'link'
        png_icc_profile_error(png_ptr, colorspace, name, cls,
                              "unexpected DeviceLink ICC profile class");
        return 0;
    }
    if (cls == 0x6e6d636cu) // 'nmcl'
        png_icc_profile_error(png_ptr, nullptr, name, cls,
                              "unexpected NamedColor ICC profile class");
    else if (cls != 0x6d6e7472u && cls != 0x70727472u && // 'mntr' 'prtr'
             cls != 0x73636e72u && cls != 0x73706163u) // 'scnr' 'spac'
        png_icc_profile_error(png_ptr, nullptr, name, cls,
                              "unrecognized ICC profile class");
    uint32 pcs = ReadBe32(profile + 20);
    if (pcs == 0x4c616220u || pcs == 0x58595a20u) // 'Lab ' 'XYZ '
        return 1;
    png_icc_profile_error(png_ptr, colorspace, name, pcs,
                          "unexpected ICC PCS encoding");
    return 0;
}

int32 png_icc_check_tag_table(png_struct_def* png_ptr,
                              png_colorspace* colorspace, const char* name,
                              uint32 length, const uint8* profile) {
    uint32 count = ReadBe32(profile + 128);
    for (uint32 i = 0; i < count; ++i) {
        const uint8* entry = profile + 132 + i * 12;
        uint32 sig = ReadBe32(entry);
        uint32 offset = ReadBe32(entry + 4);
        uint32 size = ReadBe32(entry + 8);
        if (offset > length || size > length - offset) {
            png_icc_profile_error(png_ptr, colorspace, name, sig,
                                  "ICC profile tag outside profile");
            return 0;
        }
        if (offset & 3)
            png_icc_profile_error(png_ptr, nullptr, name, sig,
                                  "ICC profile tag start not a multiple of 4");
    }
    return 1;
}

void png_icc_set_sRGB(png_struct_def* png_ptr, png_colorspace* colorspace,
                      const uint8* profile, uint32 adler) {
    if ((png_ptr->options & 0x30) == 0x30)
        return;
    struct KnownProfile {
        uint32 adler;
        uint32 crc;
        uint32 length;
        uint32 id[4];
        uint16 intent;
    };
    // TERAMATI rodata table, 7 entries.
    static const KnownProfile kKnown[7] = {
        {0x0a3fd9f6, 0x3b8772b9, 0xbe8,
         {0x29f83dde, 0xaff255ae, 0x7842fae4, 0xca83390d}, 0},
        {0x4909e5e1, 0x427ebb21, 0xbec,
         {0xc95bd637, 0xe95d8a3b, 0x0df38f99, 0xc1320389}, 1},
        {0xfd2144a1, 0x306fd8ae, 0xee3c,
         {0xfc663378, 0x37e2886b, 0xfd72e983, 0x8228f1b8}, 0},
        {0x209c35d2, 0xbbef7812, 0xee20,
         {0x34562abf, 0x994ccd06, 0x6d2c5721, 0xd0d68c5d}, 0},
        {0xa054d762, 0x5d5129ce, 0xbd0, {0, 0, 0, 0}, 1},
        {0xf784f3fb, 0x182ea552, 0xc48, {0, 0, 0, 0}, 0},
        {0x0398f3fc, 0xf29e526d, 0xc48, {0, 0, 0, 0}, 1},
    };
    uint32 length = ReadBe32(profile);
    uint32 intent = ReadBe32(profile + 64);
    for (int i = 0; i < 7; ++i) {
        const KnownProfile& k = kKnown[i];
        if (k.length != length || k.intent != intent)
            continue;
        bool id_match = true;
        for (int j = 0; j < 4; ++j)
            if (k.id[j] != ReadBe32(profile + 84 + j * 4))
                id_match = false;
        if (!id_match)
            continue;
        uint32 actual_adler = adler;
        if (actual_adler == 0)
            actual_adler = static_cast<uint32>(
                adler32(adler32(0, nullptr, 0), profile, length));
        uint32 actual_crc = static_cast<uint32>(
            crc32(crc32(0, nullptr, 0), profile, length));
        if (actual_adler != k.adler || actual_crc != k.crc) {
            png_chunk_report(
                png_ptr,
                "Not recognizing known sRGB profile that has been edited", 0);
            return;
        }
        if (i == 5 || i == 6)
            png_chunk_report(png_ptr, "known incorrect sRGB profile", 2);
        else if (i == 4)
            png_chunk_report(png_ptr,
                             "out-of-date sRGB profile with no signature", 0);
        png_colorspace_set_sRGB(png_ptr, colorspace,
                                static_cast<int32>(intent));
        return;
    }
}

int32 png_colorspace_set_ICC(png_struct_def* png_ptr,
                             png_colorspace* colorspace, const char* name,
                             uint32 length, const uint8* profile,
                             int32 color_type) {
    if (colorspace->flags & 0x8000)
        return 0;
    // Quirk TERAMATI: no user_chunk_malloc_max check on this path.
    if (length <= 131) {
        png_icc_profile_error(png_ptr, colorspace, name, length, "too short");
        return 0;
    }
    if (png_icc_check_header(png_ptr, colorspace, name, length, profile,
                             color_type) == 0)
        return 0;
    if (png_icc_check_tag_table(png_ptr, colorspace, name, length, profile) ==
        0)
        return 0;
    png_icc_set_sRGB(png_ptr, colorspace, profile, 0);
    return 1;
}

void png_colorspace_set_rgb_coefficients(png_struct_def* png_ptr) {
    if (png_ptr->rgb_to_gray_coefficients_set != 0)
        return;
    if (!(png_ptr->colorspace.flags & 0x2))
        return;
    int32 yr = png_ptr->colorspace.end_points_XYZ.red_Y;
    int32 yg = png_ptr->colorspace.end_points_XYZ.green_Y;
    int32 yb = png_ptr->colorspace.end_points_XYZ.blue_Y;
    int64 sum = static_cast<int64>(yr) + yg + yb;
    if (yr < 0 || sum < 1)
        png_error(png_ptr, "internal error handling cHRM->XYZ");
    int32 red, green, blue;
    if (!MuldivInlined(&red, yr, 32768, static_cast<int32>(sum)) ||
        yg < 0 || static_cast<uint32>(red) > 0x8000)
        png_error(png_ptr, "internal error handling cHRM->XYZ");
    if (!MuldivInlined(&green, yg, 32768, static_cast<int32>(sum)) ||
        yb < 0 || static_cast<uint32>(green) > 0x8000)
        png_error(png_ptr, "internal error handling cHRM->XYZ");
    blue = 0;
    if (yb != 0 &&
        !MuldivInlined(&blue, yb, 32768, static_cast<int32>(sum)))
        png_error(png_ptr, "internal error handling cHRM->XYZ");
    if (static_cast<uint32>(blue) > 0x8000)
        png_error(png_ptr, "internal error handling cHRM->XYZ");
    int32 total = red + green + blue;
    if (total > 0x8001)
        png_error(png_ptr, "internal error handling cHRM->XYZ");
    int32 diff = total == 0x8001 ? -1 : (total < 0x8000 ? 1 : 0);
    if (diff != 0) {
        // Tie order TERAMATI: green, then red, then blue.
        if (green >= red && green >= blue)
            green += diff;
        else if (red >= blue)
            red += diff;
        else
            blue += diff;
    }
    if (red + green + blue != 0x8000)
        png_error(png_ptr, "internal error handling cHRM coefficients");
    png_ptr->rgb_to_gray_red_coeff = static_cast<uint16>(red);
    png_ptr->rgb_to_gray_green_coeff = static_cast<uint16>(green);
    // Quirk TERAMATI: coefficients_set flag is not set here.
}

int32 png_muldiv(int32* res, int32 a, int32 b, int32 c) {
    if (c == 0)
        return 0;
    return MuldivInlined(res, a, b, c) ? 1 : 0;
}

void png_check_IHDR(png_struct_def* png_ptr, uint32 width, uint32 height,
                    int32 bit_depth, int32 color_type, int32 interlace_type,
                    int32 compression_type, int32 filter_type) {
    bool error = false;
    auto report = [&](const char* msg, bool is_error) {
        png_warning(png_ptr, msg);
        if (is_error)
            error = true;
    };
    if (width == 0)
        report("Image width is zero in IHDR", true);
    else if (width & 0x80000000u)
        report("Invalid image width in IHDR", true);
    else if (png_ptr->user_width_max < width)
        report("Image width exceeds user limit in IHDR", true);

    if (height == 0)
        report("Image height is zero in IHDR", true);
    else if (height & 0x80000000u)
        report("Invalid image height in IHDR", true);
    else if (png_ptr->user_height_max < height)
        report("Image height exceeds user limit in IHDR", true);

    if (static_cast<uint32>(bit_depth) > 16 ||
        ((0x10116u >> bit_depth) & 1) == 0)
        report("Invalid bit depth in IHDR", true);

    if (static_cast<uint32>(color_type) > 6 || (color_type | 4) == 5)
        report("Invalid color type in IHDR", true);

    if ((bit_depth > 8 && color_type == 3) ||
        (bit_depth < 8 && (color_type == 4 || (color_type | 4) == 6)))
        report("Invalid color type/bit depth combination in IHDR", true);

    // Quirk TERAMATI: negative interlace_type passes.
    if (interlace_type >= 2)
        report("Unknown interlace method in IHDR", true);

    if (compression_type != 0)
        report("Unknown compression method in IHDR", true);

    if ((png_ptr->mode & 0x1000) && png_ptr->mng_features_permitted != 0)
        report("MNG features are not allowed in a PNG datastream", false);

    if (filter_type != 0) {
        bool mng_filter_ok = filter_type == 64 &&
                             (png_ptr->mng_features_permitted & 4) &&
                             (color_type | 4) == 6 &&
                             !(png_ptr->mode & 0x1000);
        if (!mng_filter_ok)
            report("Unknown filter method in IHDR", true);
        if (png_ptr->mode & 0x1000)
            report("Invalid filter method in IHDR", false);
    }

    if (error)
        png_error(png_ptr, "Invalid IHDR data");
}

int32 png_check_fp_number(const char* string, size_t size, int32* statep,
                          size_t* wherep) {
    int32 state = *statep;
    size_t where = *wherep;
    while (where < size) {
        char c = string[where];
        int32 cls;
        if (c == '+')
            cls = 4;
        else if (c == '-')
            cls = 0x84;
        else if (c == '.')
            cls = 0x10;
        else if (c == '0')
            cls = 8;
        else if (c >= '1' && c <= '9')
            cls = 0x108;
        else if (c == 'e' || c == 'E')
            cls = 0x20;
        else
            break;
        int32 key = (cls | (state & 3)) & 0x3f;
        bool stop = false;
        switch (key) {
        case 4:
            if (state & 0x3c)
                stop = true;
            else
                state |= cls;
            break;
        case 6:
            if (state & 0x3c)
                stop = true;
            else
                state |= 4;
            break;
        case 8:
            if (state & 0x10)
                state = (state & 0x180) | 0x11;
            state |= cls;
            state |= 0x40;
            break;
        case 9:
            state |= cls | 0x40;
            break;
        case 10:
            state |= 0x48;
            break;
        case 16:
            if (state & 0x10)
                stop = true;
            else if (state & 8)
                state |= 0x10;
            else
                state = (state & 0x1c0) | 0x11;
            break;
        case 32:
        case 33:
            if (!(state & 8))
                stop = true;
            else
                state = (state & 0x1c0) | 2;
            break;
        default:
            stop = true;
            break;
        }
        if (stop)
            break;
        ++where;
    }
    *statep = state;
    *wherep = where;
    return (state >> 3) & 1;
}

int32 png_check_fp_string(const char* string, size_t size) {
    int32 state = 0;
    size_t where = 0;
    if (!png_check_fp_number(string, size, &state, &where))
        return 0;
    if (where == size || string[where] == '\0')
        return state;
    return 0;
}

void png_ascii_from_fp(png_struct_def* png_ptr, char* ascii, size_t size,
                       double fp, uint32 precision) {
    if (precision == 0)
        precision = 15;
    else if (precision > 16)
        precision = 16;
    if (size < precision + 5)
        png_error(png_ptr, "ASCII conversion buffer too small");

    char* out = ascii;
    if (!(fp >= 0)) { // quirk TERAMATI: NaN gets a minus sign
        *out++ = '-';
        fp = -fp;
    }
    if (fp < std::numeric_limits<double>::min()) {
        *out++ = '0';
        *out = '\0';
        return;
    }
    if (!(fp <= std::numeric_limits<double>::max())) {
        std::memcpy(out, "inf", 4);
        return;
    }

    // shortcut: digit signifikan dari snprintf %.*e (pembulatan
    // benar), lalu bentuk keluaran sama seperti loop digit asli
    // (bentuk fixed/eksponen per aturan di bawah, nol ekor dipangkas). Loop
    // manual sebelumnya salah membulatkan 1e-10 prec=15 menjadi
    // 9.99999999999999E-11 (r10); orig 1E-10. Kuirk digit
    // terakhir loop asli pada prec=16 BELUM TERBUKTI.
    char tmp[40];
    std::snprintf(tmp, sizeof tmp, "%.*e",
                  static_cast<int>(precision) - 1, fp);
    char digits[17];
    uint32 ndig = 0;
    const char* tp = tmp;
    while (*tp && *tp != 'e' && *tp != 'E') {
        if (*tp >= '0' && *tp <= '9') digits[ndig++] = *tp;
        ++tp;
    }
    int32 e = std::atoi(tp + 1) + 1; // value = 0.digits * 10^e
    (void)ndig;
    uint32 ndigits = precision;
    while (ndigits > 1 && digits[ndigits - 1] == '0')
        --ndigits;

    // Fixed vs exponential (TERAMATI disasm 0x28EB80): the
    // original writes significant digits, saturating its
    // digits-before-point counter at -1 past the point, then
    // uses E form iff that counter is still >= 3 (or the
    // value needed leading zeros beyond 0.01, counter < -1
    // in effect). In 0.digits * 10^e terms: fixed iff
    // e >= -1 and e - ndigits <= 2. So 123456.789 is fixed
    // at precision 6/15 but 1E5 at precision 1, and 1E10 is
    // exponential at every precision (r11 lib2: orig
    // 123456.789 vs rev 1.23456789E5).
    if (e >= -1 &&
        e - static_cast<int32>(ndigits) <= 2) {
        // Fixed form: value = 0.digits * 10^e
        if (e <= 0) {
            *out++ = '0';
            *out++ = '.';
            for (int32 i = 0; i < -e; ++i)
                *out++ = '0';
            for (uint32 i = 0; i < ndigits; ++i)
                *out++ = digits[i];
        } else {
            for (int32 i = 0; i < e; ++i)
                *out++ = i < static_cast<int32>(ndigits) ? digits[i] : '0';
            if (ndigits > static_cast<uint32>(e)) {
                *out++ = '.';
                for (uint32 i = static_cast<uint32>(e); i < ndigits; ++i)
                    *out++ = digits[i];
            }
        }
    } else {
        *out++ = digits[0];
        if (ndigits > 1) {
            *out++ = '.';
            for (uint32 i = 1; i < ndigits; ++i)
                *out++ = digits[i];
        }
        *out++ = 'E';
        int32 exp_out = e - 1;
        if (exp_out < 0) {
            *out++ = '-';
            exp_out = -exp_out;
        }
        char rev[8];
        int32 n = 0;
        do {
            rev[n++] = static_cast<char>('0' + exp_out % 10);
            exp_out /= 10;
        } while (exp_out > 0);
        while (n > 0)
            *out++ = rev[--n];
    }
    *out = '\0';
}

void png_ascii_from_fixed(png_struct_def* png_ptr, char* ascii, size_t size,
                          int32 fixed) {
    if (size < 13)
        png_error(png_ptr, "ASCII conversion buffer too small");
    char* out = ascii;
    uint32 value;
    if (fixed < 0) {
        *out++ = '-';
        value = 0u - static_cast<uint32>(fixed); // INT_MIN works unsigned
    } else {
        value = static_cast<uint32>(fixed);
    }
    uint32 whole = value / 100000;
    uint32 frac = value % 100000;
    // Quirk TERAMATI (disasm 0x28EE64: fewer than 6 digits
    // skips the whole-part write entirely): a nonzero
    // magnitude below 1 gets no leading zero, e.g. 45455 ->
    // ".45455", 1 -> ".00001", -1 -> "-.00001" (r11 lib2
    // ascii_fixed segment: 2 failures + 1 near miss).
    if (whole != 0 || frac == 0) {
        char rev[12];
        int32 n = 0;
        do {
            rev[n++] = static_cast<char>('0' + whole % 10);
            whole /= 10;
        } while (whole > 0);
        while (n > 0)
            *out++ = rev[--n];
    }
    if (frac != 0) {
        char fdigits[5];
        for (int32 i = 4; i >= 0; --i) {
            fdigits[i] = static_cast<char>('0' + frac % 10);
            frac /= 10;
        }
        int32 last = 4;
        while (fdigits[last] == '0')
            --last;
        *out++ = '.';
        for (int32 i = 0; i <= last; ++i)
            *out++ = fdigits[i];
    }
    *out = '\0';
}

int32 png_fixed(double fp) {
    double r = std::floor(fp * 100000.0 + 0.5);
    if (!(r >= -2147483648.0 && r <= 2147483647.0))
        png_fixed_error();
    return static_cast<int32>(r);
}

int32 png_muldiv_warn(png_struct_def* png_ptr, int32 a, int32 b, int32 c) {
    int32 res;
    if (png_muldiv(&res, a, b, c))
        return res;
    png_warning(png_ptr, "fixed point overflow ignored");
    return 0;
}

int32 png_reciprocal(int32 a) {
    if (a == 0)
        return 0;
    double r = std::floor(1e10 / a + 0.5);
    if (!(r >= -2147483648.0 && r <= 2147483647.0))
        return 0;
    return static_cast<int32>(r);
}

int32 png_gamma_significant(int32 gamma) {
    return static_cast<uint32>(gamma - 95000) > 10000 ? 1 : 0;
}

int32 png_reciprocal2(int32 a, int32 b) {
    if (a == 0 || b == 0)
        return 0;
    double r = std::floor(1e15 / a / b + 0.5);
    if (!(r >= -2147483648.0 && r <= 2147483647.0))
        return 0;
    return static_cast<int32>(r);
}

int32 png_gamma_8bit_correct(int32 value, int32 gamma) {
    if (static_cast<uint32>(value - 1) > 253)
        return value;
    double r = std::pow(value / 255.0, gamma * 1e-5) * 255.0 + 0.5;
    return static_cast<int32>(std::floor(r));
}

int32 png_gamma_16bit_correct(int32 value, int32 gamma) {
    if (static_cast<uint32>(value - 1) > 0xfffd)
        return value;
    double r = std::pow(value / 65535.0, gamma * 1e-5) * 65535.0 + 0.5;
    return static_cast<int32>(std::floor(r));
}

int32 png_gamma_correct(png_struct_def* png_ptr, int32 value, int32 gamma) {
    if (png_ptr->bit_depth == 8)
        return png_gamma_8bit_correct(value, gamma) & 0xff;
    return png_gamma_16bit_correct(value, gamma);
}

void png_destroy_gamma_table(png_struct_def* png_ptr) {
    png_free(png_ptr, png_ptr->gamma_table);
    png_ptr->gamma_table = nullptr;

    auto destroy_16 = [&](uint16**& table) {
        if (table == nullptr)
            return;
        // Quirk TERAMATI: segment count is 1 << (8 - gamma_shift); a shift
        // of 31 makes the count computation skip the loop entirely.
        int32 count = png_ptr->gamma_shift == 31
                          ? 0
                          : (1 << (8 - png_ptr->gamma_shift));
        for (int32 i = 0; i < count; ++i)
            png_free(png_ptr, table[i]);
        png_free(png_ptr, table);
        table = nullptr;
    };

    destroy_16(png_ptr->gamma_16_table);
    png_free(png_ptr, png_ptr->gamma_from_1);
    png_ptr->gamma_from_1 = nullptr;
    png_free(png_ptr, png_ptr->gamma_to_1);
    png_ptr->gamma_to_1 = nullptr;
    destroy_16(png_ptr->gamma_16_from_1);
    destroy_16(png_ptr->gamma_16_to_1);
}

void png_build_16bit_table(png_struct_def* png_ptr, uint16*** table,
                           int32 gamma_shift, int32 gamma) {
    int32 segments = 1 << (8 - gamma_shift);
    int32 max_index = (1 << (16 - gamma_shift)) - 1;
    auto** rows = static_cast<uint16**>(
        png_calloc(png_ptr, static_cast<size_t>(segments) * sizeof(uint16*)));
    *table = rows;
    bool significant = png_gamma_significant(gamma) != 0;
    for (int32 segment = 0; segment < segments; ++segment) {
        auto* row = static_cast<uint16*>(png_malloc(png_ptr, 512));
        rows[segment] = row;
        for (int32 j = 0; j < 256; ++j) {
            int32 index = (j << (8 - gamma_shift)) + segment;
            int32 value;
            if (significant) {
                double r = std::pow((index + 0.5) / max_index,
                                    gamma * 1e-5) *
                               65535.0 +
                           0.5;
                value = static_cast<int32>(std::floor(r));
            } else if (gamma_shift == 0) {
                value = index;
            } else {
                value = static_cast<int32>(
                    ((static_cast<int64>(index) << 16) - index +
                     (1 << (15 - gamma_shift))) /
                    max_index);
            }
            row[j] = static_cast<uint16>(value);
        }
    }
}

// Fill a 256-entry 8-bit gamma table (TERAMATI shape: identity when the
// gamma is not significant, pow curve otherwise).
static void FillGamma8Table(uint8* table, int32 gamma) {
    if (!png_gamma_significant(gamma)) {
        for (int32 i = 0; i < 256; ++i)
            table[i] = static_cast<uint8>(i);
    } else {
        for (int32 i = 0; i < 256; ++i)
            table[i] = static_cast<uint8>(png_gamma_8bit_correct(i, gamma));
    }
}

void png_build_gamma_table(png_struct_def* png_ptr, int32 bit_depth) {
    if (png_ptr->gamma_table != nullptr ||
        png_ptr->gamma_16_table != nullptr) {
        png_warning(png_ptr, "gamma table being rebuilt");
        png_destroy_gamma_table(png_ptr);
    }
    const int32 file_gamma = png_ptr->colorspace.gamma;
    const int32 screen_gamma = png_ptr->screen_gamma;

    if (bit_depth <= 8) {
        int32 gamma;
        if (screen_gamma < 1)
            gamma = kFp1;
        else if (file_gamma == 0)
            gamma = 0;
        else
            gamma = png_reciprocal2(file_gamma, screen_gamma);
        png_ptr->gamma_table =
            static_cast<uint8*>(png_malloc(png_ptr, 256));
        FillGamma8Table(png_ptr->gamma_table, gamma);

        if (png_ptr->transformations & 0x600080) {
            png_ptr->gamma_to_1 =
                static_cast<uint8*>(png_malloc(png_ptr, 256));
            FillGamma8Table(png_ptr->gamma_to_1,
                            file_gamma > 0 ? png_reciprocal(file_gamma) : 0);
            png_ptr->gamma_from_1 =
                static_cast<uint8*>(png_malloc(png_ptr, 256));
            FillGamma8Table(png_ptr->gamma_from_1,
                            screen_gamma >= 1
                                ? png_reciprocal(screen_gamma)
                                : file_gamma);
        }
        return;
    }

    // bit_depth > 8: derive gamma_shift from the significant bits.
    int32 sig;
    if (png_ptr->color_type & 2) {
        sig = png_ptr->sig_bit.red;
        if (png_ptr->sig_bit.green > sig)
            sig = png_ptr->sig_bit.green;
        if (png_ptr->sig_bit.blue > sig)
            sig = png_ptr->sig_bit.blue;
    } else {
        sig = png_ptr->sig_bit.gray;
    }
    int32 shift = static_cast<uint32>(sig - 1) < 15 ? 16 - sig : 0;
    if (shift < 5 && (png_ptr->transformations & 0x4000400))
        shift = 5;
    if (shift > 8)
        shift = 8;
    png_ptr->gamma_shift = shift;

    if (png_ptr->transformations & 0x4000400) {
        // Inline 16-bit table with exponent file_gamma * screen_gamma.
        double exponent;
        if (screen_gamma < 1) {
            exponent = 1.0;
        } else {
            double fixed = std::floor(file_gamma * 1e-5 * screen_gamma + 0.5);
            exponent = (fixed >= -2147483648.0 && fixed <= 2147483647.0)
                           ? fixed * 1e-5
                           : 0.0;
        }
        int32 segments = 1 << (8 - shift);
        auto** rows = static_cast<uint16**>(png_calloc(
            png_ptr, static_cast<size_t>(segments) * sizeof(uint16*)));
        png_ptr->gamma_16_table = rows;
        for (int32 i = 0; i < segments; ++i)
            rows[i] = static_cast<uint16*>(png_malloc(png_ptr, 512));
        int32 max_index = (1 << (16 - shift)) - 1;
        int32 filled = 0;
        for (int32 i = 0; i < 255; ++i) { // 255 handled by the 0xffff fill
            int32 value = i * 257;
            double r = std::pow((value + 128) / 65535.0, exponent) * 65535.0 +
                       0.5;
            int32 corrected = static_cast<int32>(std::floor(r));
            int32 threshold = static_cast<int32>(
                (static_cast<int64>(max_index) * corrected + 32768) / 65535);
            while (filled <= threshold && filled < (segments << 8)) {
                rows[filled & (segments - 1)][filled >> (8 - shift)] =
                    static_cast<uint16>(value);
                ++filled;
            }
        }
        while (filled < (segments << 8)) {
            rows[filled & (segments - 1)][filled >> (8 - shift)] = 0xffff;
            ++filled;
        }
    } else {
        int32 gamma;
        if (screen_gamma < 1)
            gamma = kFp1;
        else if (file_gamma == 0)
            gamma = 0;
        else
            gamma = png_reciprocal2(file_gamma, screen_gamma);
        png_build_16bit_table(png_ptr, &png_ptr->gamma_16_table, shift,
                              gamma);
    }

    if (png_ptr->transformations & 0x600080) {
        png_build_16bit_table(
            png_ptr, &png_ptr->gamma_16_to_1, shift,
            file_gamma > 0 ? png_reciprocal(file_gamma) : 0);
        png_build_16bit_table(png_ptr, &png_ptr->gamma_16_from_1, shift,
                              screen_gamma >= 1
                                  ? png_reciprocal(screen_gamma)
                                  : file_gamma);
    }
}

int32 png_set_option(png_struct_def* png_ptr, int32 option, int32 onoff) {
    if (png_ptr == nullptr || static_cast<uint32>(option) > 11 ||
        (option & 1))
        return 1;
    int32 old = static_cast<int32>((png_ptr->options >> option) & 3);
    uint32 value = onoff != 0 ? 3 : 2;
    // Quirk TERAMATI: options is truncated to its low byte.
    png_ptr->options =
        ((png_ptr->options & ~(3u << option)) | (value << option)) & 0xff;
    return old;
}

void png_image_free(png_image* image) {
    if (image != nullptr && image->opaque != nullptr &&
        image->opaque->error_buf == nullptr) {
        png_safe_execute(image, &png_image_free_function, image);
        image->opaque = nullptr;
    }
}

int32 png_image_free_function(png_image* image) {
    png_control* control = image->opaque;
    if (control->png_ptr == nullptr)
        return 0;
    if (control->flags & 2) { // owned_file
        control->flags &= ~2u;
        auto* fp = static_cast<std::FILE*>(control->png_ptr->io_ptr);
        if (fp != nullptr) {
            control->png_ptr->io_ptr = nullptr;
            std::fclose(fp);
        }
    }
    png_control copy = *control;
    image->opaque = &copy;
    // TERAMATI disasm orig 0x290004-0x29002c: png_free(png_ptr,
    // control) frees the png_control itself, not error_buf
    // (a stack jmp_buf owned by png_safe_execute). The former
    // rev freed error_buf, which forced the heap-jmp_buf
    // workaround in png_safe_execute and leaked control.
    png_free(copy.png_ptr, control);
    if (copy.flags & 1) // for_write
        png_destroy_write_struct(&copy.png_ptr, &copy.info_ptr);
    else
        png_destroy_read_struct(&copy.png_ptr, &copy.info_ptr, nullptr);
    return 1;
}

int32 png_image_error(png_image* image, const char* message) {
    // Quirk TERAMATI: no null check on image before the safecat.
    png_safecat(image->message, 64, 0, message);
    image->warning_or_error |= 2;
    png_image_free(image);
    return 0;
}

} // extern "C"
