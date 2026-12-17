// L15_libpng: pngset.c setters, reversed from disassembly of
// libGTASA.so (SHA-256 ab39a4ce...; addresses per function below).
// Modern libpng logic in the lpng1012 directory (TERAMATI).
// Quirks are preserved and labelled; deliberate shortcuts are
// commented as such. Status: reversed, not verified.

#include "library/libpng/L15PngSet.h"

#include <climits>
#include <cstring>

using namespace L15Png;

namespace {

// Highest set bit of a nonzero value: the original loop
//   while (loc != (loc & -loc)) loc ^= loc & -loc;
// (TERAMATI in png_set_unknown_chunks / _location).
uint32 HighestBit(uint32 v) {
    while (v != (v & (~v + 1u)))
        v ^= v & (~v + 1u);
    return v;
}

} // namespace

extern "C" {

// 0x2A2F4C
void png_set_bKGD(png_struct_def* png_ptr, png_info_def* info_ptr,
                  const png_color_16* background) {
    if (png_ptr == nullptr || info_ptr == nullptr || background == nullptr)
        return;
    info_ptr->background = *background;
    info_ptr->valid |= 0x20;
}

// 0x2A2F78. Array order red,green,blue,white (TERAMATI stack build).
void png_set_cHRM_fixed(png_struct_def* png_ptr, png_info_def* info_ptr,
                        png_fixed_point white_x, png_fixed_point white_y,
                        png_fixed_point red_x, png_fixed_point red_y,
                        png_fixed_point green_x, png_fixed_point green_y,
                        png_fixed_point blue_x, png_fixed_point blue_y) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    const png_fixed_point xy[8] = {red_x,   red_y,   green_x, green_y,
                                   blue_x,  blue_y,  white_x, white_y};
    if (png_colorspace_set_chromaticities(png_ptr, &info_ptr->colorspace, xy,
                                          2) != 0)
        info_ptr->colorspace.flags |= 0x10;
    png_colorspace_sync_info(png_ptr, info_ptr);
}

// 0x2A2FF0
void png_set_cHRM_XYZ_fixed(png_struct_def* png_ptr, png_info_def* info_ptr,
                            png_fixed_point red_X, png_fixed_point red_Y,
                            png_fixed_point red_Z, png_fixed_point green_X,
                            png_fixed_point green_Y, png_fixed_point green_Z,
                            png_fixed_point blue_X, png_fixed_point blue_Y,
                            png_fixed_point blue_Z) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    const png_fixed_point xyz[9] = {red_X,  red_Y,  red_Z,  green_X, green_Y,
                                    green_Z, blue_X, blue_Y, blue_Z};
    if (png_colorspace_set_endpoints(png_ptr, &info_ptr->colorspace, xyz,
                                     2) != 0)
        info_ptr->colorspace.flags |= 0x10;
    png_colorspace_sync_info(png_ptr, info_ptr);
}

// 0x2A3070. Quirk: png_fixed conversions run before the null
// checks (TERAMATI), so a null png_ptr still reaches png_fixed.
void png_set_cHRM(png_struct_def* png_ptr, png_info_def* info_ptr,
                  double white_x, double white_y, double red_x, double red_y,
                  double green_x, double green_y, double blue_x,
                  double blue_y) {
    const png_fixed_point xy[8] = {
        png_fixed(png_ptr, "cHRM Red X", red_x),
        png_fixed(png_ptr, "cHRM Red Y", red_y),
        png_fixed(png_ptr, "cHRM Green X", green_x),
        png_fixed(png_ptr, "cHRM Green Y", green_y),
        png_fixed(png_ptr, "cHRM Blue X", blue_x),
        png_fixed(png_ptr, "cHRM Blue Y", blue_y),
        png_fixed(png_ptr, "cHRM White X", white_x),
        png_fixed(png_ptr, "cHRM White Y", white_y),
    };
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    if (png_colorspace_set_chromaticities(png_ptr, &info_ptr->colorspace, xy,
                                          2) != 0)
        info_ptr->colorspace.flags |= 0x10;
    png_colorspace_sync_info(png_ptr, info_ptr);
}

// 0x2A31F0. Same pre-null-check conversion quirk; name strings
// reuse the cHRM X/Y names plus "cHRM * Z" (TERAMATI).
void png_set_cHRM_XYZ(png_struct_def* png_ptr, png_info_def* info_ptr,
                      double red_X, double red_Y, double red_Z,
                      double green_X, double green_Y, double green_Z,
                      double blue_X, double blue_Y, double blue_Z) {
    const png_fixed_point xyz[9] = {
        png_fixed(png_ptr, "cHRM Red X", red_X),
        png_fixed(png_ptr, "cHRM Red Y", red_Y),
        png_fixed(png_ptr, "cHRM Red Z", red_Z),
        png_fixed(png_ptr, "cHRM Green X", green_X),
        png_fixed(png_ptr, "cHRM Green Y", green_Y),
        png_fixed(png_ptr, "cHRM Green Z", green_Z),
        png_fixed(png_ptr, "cHRM Blue X", blue_X),
        png_fixed(png_ptr, "cHRM Blue Y", blue_Y),
        png_fixed(png_ptr, "cHRM Blue Z", blue_Z),
    };
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    if (png_colorspace_set_endpoints(png_ptr, &info_ptr->colorspace, xyz,
                                     2) != 0)
        info_ptr->colorspace.flags |= 0x10;
    png_colorspace_sync_info(png_ptr, info_ptr);
}

// 0x2A3390. Dead API: unconditional warning, no null check.
void png_set_eXIf(png_struct_def* png_ptr, png_info_def*, int32, png_byte*) {
    png_warning(png_ptr, "png_set_eXIf does not work; use png_set_eXIf_1");
}

// 0x2A339C. Quirk: num_exif is stored before the allocation, so
// it survives an allocation failure (TERAMATI).
void png_set_eXIf_1(png_struct_def* png_ptr, png_info_def* info_ptr,
                    int32 num_exif, png_byte* exif) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    if (info_ptr->exif != nullptr) {
        png_free(png_ptr, info_ptr->exif);
        info_ptr->exif = nullptr;
    }
    info_ptr->num_exif = num_exif;
    info_ptr->exif = static_cast<png_byte*>(
        png_malloc_warn(png_ptr, static_cast<std::size_t>(
                                     static_cast<int64>(num_exif))));
    if (info_ptr->exif == nullptr) {
        png_warning(png_ptr, "Insufficient memory for eXIf chunk data");
        return;
    }
    info_ptr->free_me |= 0x8000;
    if (num_exif >= 1) // byte loop in the original
        std::memcpy(info_ptr->exif, exif, static_cast<std::size_t>(num_exif));
    info_ptr->valid |= 0x10000;
}

// 0x2A3474
void png_set_gAMA_fixed(png_struct_def* png_ptr, png_info_def* info_ptr,
                        png_fixed_point file_gamma) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    png_colorspace_set_gamma(png_ptr, &info_ptr->colorspace, file_gamma);
    png_colorspace_sync_info(png_ptr, info_ptr);
}

// 0x2A34BC. png_fixed runs before the null checks (TERAMATI).
void png_set_gAMA(png_struct_def* png_ptr, png_info_def* info_ptr,
                  double file_gamma) {
    const png_fixed_point gamma = png_fixed(png_ptr, "png_set_gAMA",
                                            file_gamma);
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    png_colorspace_set_gamma(png_ptr, &info_ptr->colorspace, gamma);
    png_colorspace_sync_info(png_ptr, info_ptr);
}

// 0x2A3514. Always allocates 256 entries (0x200 bytes, TERAMATI).
void png_set_hIST(png_struct_def* png_ptr, png_info_def* info_ptr,
                  const png_uint_16* hist) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    if (static_cast<uint32>(info_ptr->num_palette - 1) >= 0x100) {
        png_warning(png_ptr,
                    "Invalid palette size, hIST allocation skipped");
        return;
    }
    png_free_data(png_ptr, info_ptr, 0x8, 0);
    info_ptr->hist =
        static_cast<png_uint_16*>(png_malloc_warn(png_ptr, 0x200));
    if (info_ptr->hist == nullptr) {
        png_warning(png_ptr, "Insufficient memory for hIST chunk data");
        return;
    }
    info_ptr->free_me |= 0x8;
    if (info_ptr->num_palette != 0)
        std::memcpy(info_ptr->hist, hist,
                    info_ptr->num_palette * sizeof(png_uint_16));
    info_ptr->valid |= 0x40;
}

// 0x2A3600. Fields are stored before png_check_IHDR runs
// (TERAMATI); channels/pixel_depth/rowbytes derived afterwards
// from the stored bytes, with the original's truncations.
void png_set_IHDR(png_struct_def* png_ptr, png_info_def* info_ptr,
                  png_uint_32 width, png_uint_32 height, int32 bit_depth,
                  int32 color_type, int32 interlace_type,
                  int32 compression_type, int32 filter_type) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    info_ptr->width = width;
    info_ptr->height = height;
    info_ptr->bit_depth = static_cast<png_byte>(bit_depth);
    info_ptr->color_type = static_cast<png_byte>(color_type);
    info_ptr->compression_type = static_cast<png_byte>(compression_type);
    info_ptr->interlace_type = static_cast<png_byte>(interlace_type);
    info_ptr->filter_type = static_cast<png_byte>(filter_type);
    png_check_IHDR(png_ptr, width, height, bit_depth & 0xff,
                   color_type & 0xff, interlace_type & 0xff,
                   compression_type & 0xff, filter_type & 0xff);

    const uint32 color = info_ptr->color_type;
    uint32 channels;
    if (color == 3)
        channels = 1;
    else {
        channels = (color & 2) | 1;
        if (color & 4)
            ++channels;
    }
    info_ptr->channels = static_cast<png_byte>(channels);
    const uint32 pixel_depth_full = info_ptr->bit_depth * (channels & 0xff);
    info_ptr->pixel_depth = static_cast<png_byte>(pixel_depth_full);
    const uint32 pixel_depth = info_ptr->pixel_depth;
    if ((pixel_depth_full & 0xf8) >= 8)
        info_ptr->rowbytes = (pixel_depth >> 3) * width;
    else
        info_ptr->rowbytes =
            (static_cast<png_size_t>(pixel_depth) * width + 7) >> 3;
}

// 0x2A36D0
void png_set_oFFs(png_struct_def* png_ptr, png_info_def* info_ptr,
                  png_int_32 offset_x, png_int_32 offset_y, int32 unit_type) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    info_ptr->x_offset = offset_x;
    info_ptr->y_offset = offset_y;
    info_ptr->offset_unit_type = static_cast<png_byte>(unit_type);
    info_ptr->valid |= 0x100;
}

// 0x2A36F0. Old pCAL allocations are not freed (TERAMATI: no
// png_free_data call); partial state survives later failures.
void png_set_pCAL(png_struct_def* png_ptr, png_info_def* info_ptr,
                  const char* purpose, png_int_32 X0, png_int_32 X1,
                  int32 type, int32 nparams, const char* units,
                  char** params) {
    if (png_ptr == nullptr || info_ptr == nullptr || purpose == nullptr ||
        units == nullptr)
        return;
    if (nparams >= 1 && params == nullptr)
        return;

    const std::size_t purpose_len = std::strlen(purpose);
    if (static_cast<uint32>(type) >= 4) {
        png_chunk_report(png_ptr, "Invalid pCAL equation type", 1);
        return;
    }
    if (static_cast<uint32>(nparams) > 0xff) {
        png_chunk_report(png_ptr, "Invalid pCAL parameter count", 1);
        return;
    }
    for (int32 i = 0; i < nparams; ++i) {
        if (params[i] == nullptr ||
            png_check_fp_string(params[i], std::strlen(params[i])) == 0) {
            png_chunk_report(png_ptr, "Invalid format for pCAL parameter",
                             1);
            return;
        }
    }

    info_ptr->pcal_purpose =
        static_cast<char*>(png_malloc_warn(png_ptr, purpose_len + 1));
    if (info_ptr->pcal_purpose == nullptr) {
        png_chunk_report(png_ptr, "Insufficient memory for pCAL purpose",
                         1);
        return;
    }
    std::memcpy(info_ptr->pcal_purpose, purpose, purpose_len + 1);
    info_ptr->pcal_X0 = X0;
    info_ptr->pcal_type = static_cast<png_byte>(type);
    info_ptr->pcal_nparams = static_cast<png_byte>(nparams);
    info_ptr->pcal_X1 = X1;

    const std::size_t units_len = std::strlen(units) + 1;
    info_ptr->pcal_units =
        static_cast<char*>(png_malloc_warn(png_ptr, units_len));
    if (info_ptr->pcal_units == nullptr) {
        png_warning(png_ptr, "Insufficient memory for pCAL units");
        return;
    }
    std::memcpy(info_ptr->pcal_units, units, units_len);

    info_ptr->pcal_params = static_cast<char**>(
        png_malloc_warn(png_ptr, static_cast<std::size_t>(nparams + 1) *
                                     sizeof(char*)));
    if (info_ptr->pcal_params == nullptr) {
        png_warning(png_ptr, "Insufficient memory for pCAL params");
        return;
    }
    std::memset(info_ptr->pcal_params, 0,
                static_cast<std::size_t>(nparams + 1) * sizeof(char*));
    for (int32 i = 0; i < nparams; ++i) {
        const std::size_t len = std::strlen(params[i]) + 1;
        info_ptr->pcal_params[i] =
            static_cast<char*>(png_malloc_warn(png_ptr, len));
        if (info_ptr->pcal_params[i] == nullptr) {
            png_warning(png_ptr, "Insufficient memory for pCAL parameter");
            return;
        }
        std::memcpy(info_ptr->pcal_params[i], params[i], len);
    }
    info_ptr->valid |= 0x400;
    info_ptr->free_me |= 0x80;
}

// 0x2A3978. Old scal strings are not freed (TERAMATI).
void png_set_sCAL_s(png_struct_def* png_ptr, png_info_def* info_ptr,
                    int32 unit, const char* width, const char* height) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    if (static_cast<uint32>(unit - 1) >= 2)
        png_error(png_ptr, "Invalid sCAL unit");

    std::size_t width_len = 0;
    if (width == nullptr || (width_len = std::strlen(width)) == 0 ||
        width[0] == '-' || png_check_fp_string(width, width_len) == 0)
        png_error(png_ptr, "Invalid sCAL width");
    std::size_t height_len = 0;
    if (height == nullptr || (height_len = std::strlen(height)) == 0 ||
        height[0] == '-' || png_check_fp_string(height, height_len) == 0)
        png_error(png_ptr, "Invalid sCAL height");

    info_ptr->scal_unit = static_cast<png_byte>(unit);
    info_ptr->scal_s_width =
        static_cast<char*>(png_malloc_warn(png_ptr, width_len + 1));
    if (info_ptr->scal_s_width == nullptr) {
        png_warning(png_ptr,
                    "Memory allocation failed while processing sCAL");
        return;
    }
    std::memcpy(info_ptr->scal_s_width, width, width_len + 1);
    info_ptr->scal_s_height =
        static_cast<char*>(png_malloc_warn(png_ptr, height_len + 1));
    if (info_ptr->scal_s_height == nullptr) {
        png_free(png_ptr, info_ptr->scal_s_width);
        info_ptr->scal_s_width = nullptr;
        png_warning(png_ptr,
                    "Memory allocation failed while processing sCAL");
        return;
    }
    std::memcpy(info_ptr->scal_s_height, height, height_len + 1);
    info_ptr->valid |= 0x4000;
    info_ptr->free_me |= 0x100;
}

// 0x2A3B04
void png_set_sCAL(png_struct_def* png_ptr, png_info_def* info_ptr, int32 unit,
                  double width, double height) {
    if (width <= 0.0) {
        png_warning(png_ptr, "Invalid sCAL width ignored");
        return;
    }
    if (height <= 0.0) {
        png_warning(png_ptr, "Invalid sCAL height ignored");
        return;
    }
    char width_buf[0x14];
    char height_buf[0x14];
    png_ascii_from_fp(png_ptr, width_buf, 0x12, 5, width);
    png_ascii_from_fp(png_ptr, height_buf, 0x12, 5, height);
    png_set_sCAL_s(png_ptr, info_ptr, unit, width_buf, height_buf);
}

// 0x2A3BD8
void png_set_sCAL_fixed(png_struct_def* png_ptr, png_info_def* info_ptr,
                        int32 unit, png_fixed_point width,
                        png_fixed_point height) {
    if (width <= 0) {
        png_warning(png_ptr, "Invalid sCAL width ignored");
        return;
    }
    if (height <= 0) {
        png_warning(png_ptr, "Invalid sCAL height ignored");
        return;
    }
    char width_buf[0x14];
    char height_buf[0x14];
    png_ascii_from_fixed(png_ptr, width_buf, 0x12, width);
    png_ascii_from_fixed(png_ptr, height_buf, 0x12, height);
    png_set_sCAL_s(png_ptr, info_ptr, unit, width_buf, height_buf);
}

// 0x2A3CA4
void png_set_pHYs(png_struct_def* png_ptr, png_info_def* info_ptr,
                  png_uint_32 res_x, png_uint_32 res_y, int32 unit_type) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    info_ptr->x_pixels_per_unit = res_x;
    info_ptr->y_pixels_per_unit = res_y;
    info_ptr->phys_unit_type = static_cast<png_byte>(unit_type);
    info_ptr->valid |= 0x80;
}

// 0x2A3CC4. png_calloc result is not null-checked (TERAMATI).
void png_set_PLTE(png_struct_def* png_ptr, png_info_def* info_ptr,
                  const png_color* palette, int32 num_palette) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    const uint32 color_type = info_ptr->color_type;
    const int32 max_palette =
        color_type == 3 ? (1 << info_ptr->bit_depth) : 256;
    if (num_palette < 0 || num_palette > max_palette) {
        if (color_type == 3)
            png_error(png_ptr, "Invalid palette length");
        png_warning(png_ptr, "Invalid palette length");
        return;
    }
    if (palette == nullptr && num_palette > 0)
        png_error(png_ptr, "Invalid palette");
    if (num_palette == 0 &&
        (png_ptr->mng_features_permitted & 1) == 0)
        png_error(png_ptr, "Invalid palette");

    png_free_data(png_ptr, info_ptr, 0x1000, 0);
    png_color* new_palette =
        static_cast<png_color*>(png_calloc(png_ptr, 0x300));
    png_ptr->palette = new_palette;
    if (num_palette >= 1)
        std::memcpy(new_palette, palette,
                    static_cast<std::size_t>(num_palette) * 3);
    info_ptr->palette = new_palette;
    png_ptr->num_palette = static_cast<png_uint_16>(num_palette);
    info_ptr->free_me |= 0x1000;
    info_ptr->valid |= 0x8;
    info_ptr->num_palette = static_cast<png_uint_16>(num_palette);
}

// 0x2A3DEC
void png_set_sBIT(png_struct_def* png_ptr, png_info_def* info_ptr,
                  const png_color_8* sig_bit) {
    if (png_ptr == nullptr || info_ptr == nullptr || sig_bit == nullptr)
        return;
    info_ptr->sig_bit = *sig_bit;
    info_ptr->valid |= 0x2;
}

// 0x2A3E18
void png_set_sRGB(png_struct_def* png_ptr, png_info_def* info_ptr,
                  int32 intent) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    png_colorspace_set_sRGB(png_ptr, &info_ptr->colorspace, intent);
    png_colorspace_sync_info(png_ptr, info_ptr);
}

// 0x2A3E60
void png_set_sRGB_gAMA_and_cHRM(png_struct_def* png_ptr,
                                png_info_def* info_ptr, int32 intent) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    if (png_colorspace_set_sRGB(png_ptr, &info_ptr->colorspace, intent) != 0)
        info_ptr->colorspace.flags |= 0x18;
    png_colorspace_sync_info(png_ptr, info_ptr);
}

// 0x2A3EB8. Bad compression method only raises png_app_error and
// processing continues (TERAMATI).
void png_set_iCCP(png_struct_def* png_ptr, png_info_def* info_ptr,
                  const char* name, int32 compression_type,
                  const png_byte* profile, png_uint_32 proflen) {
    if (png_ptr == nullptr || info_ptr == nullptr || name == nullptr ||
        profile == nullptr)
        return;
    if (compression_type != 0)
        png_app_error(png_ptr, "Invalid iCCP compression method");
    const int32 ret = png_colorspace_set_ICC(
        png_ptr, &info_ptr->colorspace, name, proflen, profile,
        info_ptr->color_type);
    png_colorspace_sync_info(png_ptr, info_ptr);
    if (ret == 0)
        return;
    info_ptr->colorspace.flags |= 0x18;

    const std::size_t name_len = std::strlen(name) + 1;
    char* name_copy = static_cast<char*>(png_malloc_warn(png_ptr, name_len));
    if (name_copy == nullptr) {
        png_benign_error(png_ptr,
                         "Insufficient memory to process iCCP chunk");
        return;
    }
    std::memcpy(name_copy, name, name_len);
    png_byte* profile_copy =
        static_cast<png_byte*>(png_malloc_warn(png_ptr, proflen));
    if (profile_copy == nullptr) {
        png_free(png_ptr, name_copy);
        png_benign_error(png_ptr,
                         "Insufficient memory to process iCCP profile");
        return;
    }
    std::memcpy(profile_copy, profile, proflen);
    png_free_data(png_ptr, info_ptr, 0x10, 0);
    info_ptr->iccp_proflen = proflen;
    info_ptr->iccp_name = name_copy;
    info_ptr->iccp_profile = profile_copy;
    info_ptr->free_me |= 0x10;
    info_ptr->valid |= 0x1000;
}

// 0x2A4024
void png_set_text(png_struct_def* png_ptr, png_info_def* info_ptr,
                  const png_text* text_ptr, int32 num_text) {
    if (png_set_text_2(png_ptr, info_ptr, text_ptr, num_text) != 0)
        png_error(png_ptr, "Insufficient memory to store text");
}

// 0x2A4058
int32 png_set_text_2(png_struct_def* png_ptr, png_info_def* info_ptr,
                     const png_text* text_ptr, int32 num_text) {
    if (text_ptr == nullptr || png_ptr == nullptr || info_ptr == nullptr ||
        num_text < 1)
        return 0;

    if (info_ptr->max_text - info_ptr->num_text < num_text) {
        if (INT_MAX - info_ptr->num_text < num_text) {
            png_chunk_report(png_ptr, "too many text chunks", 1);
            return 1;
        }
        const int32 needed = info_ptr->num_text + num_text;
        const int32 new_max =
            needed < 0x7ffffff7 ? ((needed + 8) & ~7) : INT_MAX;
        png_text* new_text = static_cast<png_text*>(png_realloc_array(
            png_ptr, info_ptr->text, info_ptr->num_text,
            new_max - info_ptr->num_text, 0x38));
        if (new_text == nullptr) {
            png_chunk_report(png_ptr, "too many text chunks", 1);
            return 1;
        }
        png_free(png_ptr, info_ptr->text);
        info_ptr->text = new_text;
        info_ptr->max_text = new_max;
        info_ptr->free_me |= 0x4000;
    }

    for (int32 i = 0; i < num_text; ++i) {
        const png_text& src = text_ptr[i];
        if (src.key == nullptr)
            continue;
        if (static_cast<uint32>(src.compression + 1) >= 4) {
            png_chunk_report(png_ptr,
                             "text compression mode is out of range", 1);
            continue;
        }
        png_text& dst = info_ptr->text[info_ptr->num_text];
        const std::size_t key_len = std::strlen(src.key);
        std::size_t lang_len = 0;
        std::size_t lang_key_len = 0;
        if (src.compression >= 1) {
            if (src.lang != nullptr)
                lang_len = std::strlen(src.lang);
            if (src.lang_key != nullptr)
                lang_key_len = std::strlen(src.lang_key);
        }
        std::size_t text_len = 0;
        if (src.text != nullptr && src.text[0] != '\0') {
            text_len = std::strlen(src.text);
            dst.compression = src.compression;
        } else {
            // TERAMATI: empty text maps compression>0 to 1, else -1.
            dst.compression = src.compression > 0 ? 1 : -1;
        }

        char* buffer = static_cast<char*>(png_malloc_base(
            png_ptr, key_len + lang_len + lang_key_len + text_len + 4));
        dst.key = buffer;
        if (buffer == nullptr) {
            png_chunk_report(png_ptr, "text chunk: out of memory", 1);
            return 1;
        }
        std::memcpy(buffer, src.key, key_len);
        buffer[key_len] = '\0';
        char* tail;
        std::size_t tail_len;
        if (src.compression >= 1) {
            dst.lang = buffer + key_len + 1;
            // Shortcut: original memcpy's even a null lang with
            // length 0; guarded here, same observable result.
            if (lang_len != 0)
                std::memcpy(dst.lang, src.lang, lang_len);
            dst.lang[lang_len] = '\0';
            dst.lang_key = dst.lang + lang_len + 1;
            if (lang_key_len != 0)
                std::memcpy(dst.lang_key, src.lang_key, lang_key_len);
            dst.lang_key[lang_key_len] = '\0';
            tail = dst.lang_key;
            tail_len = lang_key_len;
        } else {
            dst.lang = nullptr;
            dst.lang_key = nullptr;
            tail = buffer;
            tail_len = key_len;
        }
        dst.text = tail + tail_len + 1;
        if (text_len != 0)
            std::memcpy(dst.text, src.text, text_len);
        dst.text[text_len] = '\0';
        if (dst.compression > 0) {
            dst.text_length = 0;
            dst.itxt_length = text_len;
        } else {
            dst.text_length = text_len;
            dst.itxt_length = 0;
        }
        ++info_ptr->num_text;
    }
    return 0;
}

// 0x2A438C. Mode bit 0x200 suppresses the set entirely
// (TERAMATI byte test at png_ptr+0x165 bit 1).
void png_set_tIME(png_struct_def* png_ptr, png_info_def* info_ptr,
                  const png_time* mod_time) {
    if (png_ptr == nullptr || info_ptr == nullptr || mod_time == nullptr)
        return;
    if (png_ptr->mode & 0x200)
        return;
    if (static_cast<uint32>(mod_time->month - 1) > 11 ||
        static_cast<uint32>(mod_time->day - 1) > 30 ||
        mod_time->hour > 23 || mod_time->minute > 59 ||
        mod_time->second >= 61) {
        png_warning(png_ptr, "Ignoring invalid time value");
        return;
    }
    info_ptr->mod_time = *mod_time;
    info_ptr->valid |= 0x200;
}

// 0x2A4408
void png_set_tRNS(png_struct_def* png_ptr, png_info_def* info_ptr,
                  const png_byte* trans_alpha, int32 num_trans,
                  const png_color_16* trans_color) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    if (trans_alpha != nullptr) {
        png_free_data(png_ptr, info_ptr, 0x2000, 0);
        png_byte* buffer = info_ptr->trans_alpha;
        if (static_cast<uint32>(num_trans - 1) < 0x100) {
            buffer = static_cast<png_byte*>(png_malloc(png_ptr, 256));
            info_ptr->trans_alpha = buffer;
            std::memcpy(buffer, trans_alpha,
                        static_cast<std::size_t>(
                            static_cast<int64>(num_trans)));
        }
        // Quirk: out-of-range num_trans leaves the old buffer in
        // place but still mirrors it into png_ptr (TERAMATI).
        png_ptr->trans_alpha = buffer;
    }
    if (trans_color != nullptr) {
        if (info_ptr->bit_depth <= 15) {
            const uint32 max_sample = 1u << info_ptr->bit_depth;
            bool out_of_range = false;
            if (info_ptr->color_type == 2)
                out_of_range = max_sample <= trans_color->red ||
                               max_sample <= trans_color->green ||
                               max_sample <= trans_color->blue;
            else if (info_ptr->color_type == 0)
                out_of_range = max_sample <= trans_color->gray;
            if (out_of_range)
                png_warning(png_ptr, "tRNS chunk has out-of-range samples "
                                     "for bit_depth");
        }
        info_ptr->trans_color = *trans_color;
        info_ptr->num_trans = num_trans != 0 ? 1 : 0;
    } else {
        info_ptr->num_trans = static_cast<png_uint_16>(num_trans);
        if (num_trans == 0)
            return;
    }
    info_ptr->valid |= 0x10;
    info_ptr->free_me |= 0x2000;
}

// 0x2A4548. Quirk: an invalid entry (null name/entries) is
// retried, not skipped: src/dst do not advance, only the count
// decrements, so png_app_error fires once per remaining count
// (TERAMATI).
void png_set_sPLT(png_struct_def* png_ptr, png_info_def* info_ptr,
                  const png_sPLT_t* entries, int32 num) {
    if (entries == nullptr || png_ptr == nullptr || info_ptr == nullptr ||
        num < 1)
        return;
    png_sPLT_t* new_palettes = static_cast<png_sPLT_t*>(png_realloc_array(
        png_ptr, info_ptr->splt_palettes, info_ptr->splt_palettes_num, num,
        0x20));
    if (new_palettes == nullptr) {
        png_chunk_report(png_ptr, "too many sPLT chunks", 1);
        return;
    }
    png_free(png_ptr, info_ptr->splt_palettes);
    info_ptr->splt_palettes = new_palettes;
    info_ptr->free_me |= 0x20;
    png_sPLT_t* dst = new_palettes + info_ptr->splt_palettes_num;
    const png_sPLT_t* src = entries;

    while (num != 0) {
        if (src->name == nullptr || src->entries == nullptr) {
            png_app_error(png_ptr, "png_set_sPLT: invalid sPLT");
            --num;
            continue;
        }
        dst->depth = src->depth;
        const std::size_t name_len = std::strlen(src->name) + 1;
        dst->name = static_cast<char*>(png_malloc_base(png_ptr, name_len));
        if (dst->name == nullptr)
            goto out_of_memory;
        std::memcpy(dst->name, src->name, name_len);
        dst->entries = static_cast<png_sPLT_entry*>(
            png_malloc_array(png_ptr, src->nentries, 10));
        if (dst->entries == nullptr) {
            png_free(png_ptr, dst->name);
            dst->name = nullptr;
            goto out_of_memory;
        }
        dst->nentries = src->nentries;
        std::memcpy(dst->entries, src->entries,
                    static_cast<std::size_t>(src->nentries) * 10);
        info_ptr->valid |= 0x2000;
        ++info_ptr->splt_palettes_num;
        ++dst;
        ++src;
        --num;
        continue;
    out_of_memory:
        if (num < 1)
            return;
        png_chunk_report(png_ptr, "sPLT out of memory", 1);
        return;
    }
}

// 0x2A46E8. On data allocation failure the destination slot is
// reused by the next chunk (TERAMATI).
void png_set_unknown_chunks(png_struct_def* png_ptr, png_info_def* info_ptr,
                            const png_unknown_chunk* unknowns, int32 num) {
    if (unknowns == nullptr || png_ptr == nullptr || info_ptr == nullptr ||
        num < 1)
        return;
    png_unknown_chunk* new_chunks =
        static_cast<png_unknown_chunk*>(png_realloc_array(
            png_ptr, info_ptr->unknown_chunks, info_ptr->unknown_chunks_num,
            num, 0x20));
    if (new_chunks == nullptr) {
        png_chunk_report(png_ptr, "too many unknown chunks", 1);
        return;
    }
    png_free(png_ptr, info_ptr->unknown_chunks);
    info_ptr->unknown_chunks = new_chunks;
    info_ptr->free_me |= 0x200;
    png_unknown_chunk* dst = new_chunks + info_ptr->unknown_chunks_num;
    const png_unknown_chunk* src = unknowns;

    while (num > 0) {
        std::memcpy(dst->name, src->name, 4);
        dst->name[4] = 0;
        uint32 location = src->location & 0xb;
        if (location == 0) {
            if (png_ptr->mode & 0x8000)
                png_error(png_ptr,
                          "invalid location in png_set_unknown_chunks");
            png_app_warning(
                png_ptr,
                "png_set_unknown_chunks now expects a valid location");
            location = png_ptr->mode & 0xb;
            if (location == 0)
                png_error(png_ptr,
                          "invalid location in png_set_unknown_chunks");
        }
        dst->location = static_cast<png_byte>(HighestBit(location));
        if (src->size != 0) {
            dst->data =
                static_cast<png_byte*>(png_malloc_base(png_ptr, src->size));
            if (dst->data == nullptr) {
                png_chunk_report(png_ptr, "unknown chunk: out of memory",
                                 1);
                ++src;
                --num;
                continue;
            }
            std::memcpy(dst->data, src->data, src->size);
            dst->size = src->size;
        } else {
            dst->data = nullptr;
            dst->size = 0;
        }
        ++info_ptr->unknown_chunks_num;
        ++dst;
        ++src;
        --num;
    }
}

// 0x2A4894. The mode-based fallback branch in the original is
// unreachable after the app_error fix-up (TERAMATI dead code);
// only the reachable behaviour is reproduced.
void png_set_unknown_chunk_location(png_struct_def* png_ptr,
                                    png_info_def* info_ptr, int32 chunk,
                                    int32 location) {
    if (png_ptr == nullptr || info_ptr == nullptr || chunk < 0 ||
        chunk >= info_ptr->unknown_chunks_num)
        return;
    uint32 loc = static_cast<uint32>(location) & 0xb;
    if (loc == 0) {
        png_app_error(png_ptr, "invalid unknown chunk location");
        location = (location & 4) ? 1 : 8;
        loc = static_cast<uint32>(location) & 0xb;
    }
    info_ptr->unknown_chunks[chunk].location =
        static_cast<png_byte>(HighestBit(loc));
}

// 0x2A497C. Returns the stored mask; 0 for a null png_ptr.
png_uint_32 png_permit_mng_features(png_struct_def* png_ptr,
                                    png_uint_32 mng_features) {
    if (png_ptr == nullptr)
        return 0;
    png_ptr->mng_features_permitted = mng_features & 5;
    return png_ptr->mng_features_permitted;
}

// 0x2A4994. num<0 selects the built-in known-chunk list and
// stores unknown_default first (TERAMATI). Entries are 5 bytes:
// 4-byte name + keep byte.
void png_set_keep_unknown_chunks(png_struct_def* png_ptr, int32 keep,
                                 const png_byte* chunk_list, int32 num) {
    static const char known_chunks[] =
        "bKGD\0cHRM\0eXIf\0gAMA\0hIST\0iCCP\0iTXt\0oFFs\0pCAL\0"
        "pHYs\0sBIT\0sCAL\0sPLT\0sTER\0sRGB\0tEXt\0tIME\0zTXt\0";
    if (png_ptr == nullptr)
        return;
    if (static_cast<uint32>(keep) >= 4) {
        png_app_error(png_ptr, "png_set_keep_unknown_chunks: invalid keep");
        return;
    }
    if (num > 0 && chunk_list == nullptr) {
        png_app_error(png_ptr,
                      "png_set_keep_unknown_chunks: no chunk list");
        return;
    }
    if (num <= 0) {
        png_ptr->unknown_default = keep;
        if (num == 0)
            return;
        chunk_list = reinterpret_cast<const png_byte*>(known_chunks);
        num = 18;
    }

    int32 cur_num =
        png_ptr->chunk_list != nullptr
            ? static_cast<int32>(png_ptr->num_chunk_list)
            : 0;
    if (static_cast<uint32>(cur_num + num) >= 0x33333334u) {
        png_app_error(png_ptr,
                      "png_set_keep_unknown_chunks: too many chunks");
        return;
    }

    png_byte* list;
    if (keep != 0) {
        list = static_cast<png_byte*>(
            png_malloc(png_ptr, static_cast<std::size_t>(cur_num + num) * 5));
        if (cur_num != 0 && list != nullptr)
            std::memcpy(list, png_ptr->chunk_list,
                        static_cast<std::size_t>(cur_num) * 5);
    } else {
        list = png_ptr->chunk_list; // edited in place (TERAMATI)
        if (cur_num == 0)
            list = nullptr;
    }
    if (list == nullptr) {
        // Allocation failure / nothing to edit: list is dropped.
        png_ptr->num_chunk_list = 0;
        if (png_ptr->chunk_list != nullptr)
            png_free(png_ptr, png_ptr->chunk_list);
        png_ptr->chunk_list = nullptr;
        return;
    }

    for (int32 i = 0; i < num; ++i) {
        const png_byte* name = chunk_list + i * 5;
        png_byte* entry = nullptr;
        for (int32 j = 0; j < cur_num; ++j) {
            if (std::memcmp(list + j * 5, name, 4) == 0) {
                entry = list + j * 5;
                break;
            }
        }
        if (entry == nullptr) {
            if (keep == 0)
                continue;
            entry = list + cur_num * 5;
            ++cur_num;
            std::memcpy(entry, name, 4);
        }
        entry[4] = static_cast<png_byte>(keep);
    }

    // Compact out entries whose keep byte became 0.
    int32 kept = 0;
    for (int32 i = 0; i < cur_num; ++i) {
        if (list[i * 5 + 4] == 0)
            continue;
        if (kept != i)
            std::memcpy(list + kept * 5, list + i * 5, 5);
        ++kept;
    }
    if (kept == 0) {
        if (png_ptr->chunk_list != list)
            png_free(png_ptr, list);
        if (png_ptr->chunk_list != nullptr)
            png_free(png_ptr, png_ptr->chunk_list);
        png_ptr->chunk_list = nullptr;
        png_ptr->num_chunk_list = 0;
        return;
    }
    png_ptr->num_chunk_list = static_cast<uint32>(kept);
    if (png_ptr->chunk_list != list) {
        png_free(png_ptr, png_ptr->chunk_list);
        png_ptr->chunk_list = list;
    }
}

// 0x2A4B88
void png_set_read_user_chunk_fn(png_struct_def* png_ptr, void* user_chunk_ptr,
                                png_user_chunk_ptr read_user_chunk_fn) {
    if (png_ptr == nullptr)
        return;
    png_ptr->read_user_chunk_fn = read_user_chunk_fn;
    png_ptr->user_chunk_ptr = user_chunk_ptr;
}

// 0x2A4B98
void png_set_rows(png_struct_def* png_ptr, png_info_def* info_ptr,
                  png_byte** row_pointers) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    if (info_ptr->row_pointers != nullptr &&
        info_ptr->row_pointers != row_pointers)
        png_free_data(png_ptr, info_ptr, 0x40, 0);
    info_ptr->row_pointers = row_pointers;
    if (row_pointers != nullptr)
        info_ptr->valid |= 0x8000;
}

// 0x2A4BF4. Mode bit 0x8000 redirects to IDAT_read_size
// (TERAMATI byte test at png_ptr+0x165 bit 7).
void png_set_compression_buffer_size(png_struct_def* png_ptr,
                                     std::size_t size) {
    if (png_ptr == nullptr)
        return;
    if (size - 1 >= 0x7fffffff)
        png_error(png_ptr, "invalid compression buffer size");
    if (png_ptr->mode & 0x8000) {
        png_ptr->IDAT_read_size = static_cast<png_uint_32>(size);
        return;
    }
    if (png_ptr->zowner != 0) {
        png_warning(png_ptr, "Compression buffer size cannot be changed "
                             "because it is in use");
        return;
    }
    if (size <= 5) {
        png_warning(png_ptr,
                    "Compression buffer size cannot be reduced below 6");
        return;
    }
    if (png_ptr->zbuffer_size == size)
        return;
    png_free_buffer_list(png_ptr, &png_ptr->zbuffer_list);
    png_ptr->zbuffer_size = static_cast<png_uint_32>(size);
}

// 0x2A4C98
void png_set_invalid(png_struct_def* png_ptr, png_info_def* info_ptr,
                     png_uint_32 mask) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    info_ptr->valid &= ~mask;
}

// 0x2A4CB0
void png_set_user_limits(png_struct_def* png_ptr, png_uint_32 width,
                         png_uint_32 height) {
    if (png_ptr == nullptr)
        return;
    png_ptr->user_width_max = width;
    png_ptr->user_height_max = height;
}

// 0x2A4CC0
void png_set_chunk_cache_max(png_struct_def* png_ptr, png_uint_32 size) {
    if (png_ptr == nullptr)
        return;
    png_ptr->user_chunk_cache_max = size;
}

// 0x2A4CCC
void png_set_chunk_malloc_max(png_struct_def* png_ptr, std::size_t size) {
    if (png_ptr == nullptr)
        return;
    png_ptr->user_chunk_malloc_max = size;
}

// 0x2A4CD8. No null check in the original (TERAMATI).
void png_set_benign_errors(png_struct_def* png_ptr, int32 allowed) {
    if (allowed != 0)
        png_ptr->flags |= 0x700000;
    else
        png_ptr->flags &= ~0x700000u;
}

// 0x2A4CF4. No null check (TERAMATI); writes num_palette_max.
void png_set_check_for_invalid_index(png_struct_def* png_ptr, int32 allowed) {
    png_ptr->num_palette_max = allowed < 1 ? -1 : 0;
}

// 0x2A4D04. Sanitises a keyword into new_keyword (79 chars max
// stored + NUL): printable ASCII 0x21..0x7e and bytes >0xa0 are
// kept, other bytes collapse to single spaces, leading/trailing
// spaces are dropped. Returns the stored length.
int32 png_check_keyword(png_struct_def* png_ptr, const char* keyword,
                        char* new_keyword) {
    if (keyword == nullptr || keyword[0] == '\0') {
        new_keyword[0] = '\0';
        return 0;
    }
    const png_byte* in = reinterpret_cast<const png_byte*>(keyword);
    int32 out_len = 0;
    int32 bad_char = 0;
    bool prev_space = true; // w10 in the original
    bool truncated = false;

    while (*in != 0) {
        const png_byte c = *in++;
        const bool printable =
            c > 0xa0 || static_cast<uint32>(c - 0x21) <= 0x5d;
        if (printable) {
            new_keyword[out_len] = static_cast<char>(c);
            prev_space = false;
        } else if (!prev_space) {
            new_keyword[out_len] = ' ';
            if (c != ' ')
                bad_char = c; // overwritten: last bad char wins
            prev_space = true;
        } else {
            // Skipped without storing (TERAMATI); first bad char
            // on this path is remembered.
            if (bad_char == 0)
                bad_char = c;
            continue;
        }
        ++out_len;
        if (out_len > 0x4e) {
            truncated = *in != 0;
            break;
        }
    }

    if (out_len != 0 && prev_space) {
        --out_len;
        if (bad_char == 0)
            bad_char = ' ';
    }
    new_keyword[out_len] = '\0';
    if (out_len == 0)
        return 0;
    if (truncated) {
        png_warning(png_ptr, "keyword truncated");
        return out_len;
    }
    if (bad_char != 0) {
        char buffer[0x100];
        png_warning_parameter(buffer, 1, keyword);
        png_warning_parameter_signed(buffer, 2, 4, bad_char);
        png_formatted_warning(png_ptr, buffer,
                              "keyword \"@1\": bad character '0x@2'");
    }
    return out_len;
}

} // extern "C"
