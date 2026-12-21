// L16_libpng pngwrite.c (libpng 1.6.34 logic, see header). reversed.
#include "L16PngWrite.h"

#include <cerrno>
#include <cstring>

namespace {

// Linear 16-bit -> sRGB 8-bit using the original tables (externals).
// TERAMATI formula: scaled = v*255; index = scaled>>15;
// out = (base[index] + ((scaled&0x7fff)*delta[index]>>12))>>8.
uint8 GammaScaled(uint32 scaled) {
    const uint32 index = scaled >> 15;
    return static_cast<uint8>(
        (png_sRGB_base[index] +
         (((scaled & 0x7fffu) * png_sRGB_delta[index]) >> 12)) >>
        8);
}
uint8 Gamma16(uint16 v) { return GammaScaled(static_cast<uint32>(v) * 255u); }

// Alpha 16 -> 8, TERAMATI: ((a*255)+0x807f)>>16.
uint8 Alpha16To8(uint16 a) {
    return static_cast<uint8>((static_cast<uint32>(a) * 255u + 0x807fu) >> 16);
}

// Un-premultiply a 16-bit colour component against alpha, then gamma to
// 8-bit. TERAMATI branches: alpha<0x80 or comp>=alpha -> 255, comp==0 -> 0.
uint8 UnpremultiplyGamma16(uint16 comp, uint16 alpha) {
    if (alpha < 0x80 || comp >= alpha)
        return 0xff;
    if (comp == 0)
        return 0;
    uint32 scaled;
    if (alpha > 0xff7e) {
        scaled = static_cast<uint32>(comp) * 255u;
    } else {
        const uint32 inv =
            (0x7f7f8080u + (alpha >> 1)) / alpha;
        scaled = (inv * comp + 0x40u) >> 7;
    }
    return GammaScaled(scaled);
}

void InitWriteStruct(png_structp png_ptr) {
    // TERAMATI constants at 0x717e30/0x717e40 + the packed store at 0x210.
    png_ptr->zbuffer_size = 8192;
    png_ptr->compression_level = -1;
    png_ptr->compression_method = 8;
    png_ptr->compression_window_bits = 15;
    png_ptr->compression_mem_level = 8;
    png_ptr->compression_strategy = 1;
    png_ptr->text_compression_level = -1;
    png_ptr->text_compression_method = 8;
    png_ptr->text_compression_window_bits = 15;
    png_ptr->text_compression_mem_level = 8;
    png_ptr->text_compression_strategy = 0;
    png_ptr->flags |= 0x200000u;
    png_set_write_fn(png_ptr, nullptr, nullptr, nullptr);
}

void WriteTextEntries(png_structp png_ptr, png_infop info_ptr) {
    for (int32 i = 0; i < info_ptr->num_text; ++i) {
        png_text* text = &info_ptr->text[i];
        if (text->compression >= 1) {
            png_write_iTXt(png_ptr, text->compression, text->key, text->lang,
                           text->lang_key, text->text);
        } else if (text->compression == 0) {
            png_write_zTXt(png_ptr, text->key, text->text, 0);
        } else if (text->compression == -1) {
            png_write_tEXt(png_ptr, text->key, text->text, 0);
        } else {
            continue; // already written (-2/-3) or unknown: skipped
        }
        // TERAMATI: -1 becomes -3, anything else written becomes -2.
        text->compression = (text->compression == -1) ? -3 : -2;
    }
}

int ClampWindowBits(png_structp png_ptr, int bits) {
    if (bits >= 16) {
        png_warning(png_ptr, "Only compression windows <= 32k supported by PNG");
        return 15;
    }
    if (bits <= 7) {
        png_warning(png_ptr,
                    "Only compression windows >= 256 supported by PNG");
        return 8;
    }
    return bits;
}

} // namespace

extern "C" {

void png_write_info_before_PLTE(png_structp png_ptr, png_infop info_ptr) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    if ((png_ptr->mode & 0x400u) != 0)
        return;
    png_write_sig(png_ptr);
    if ((png_ptr->mode & 0x1000u) != 0 && png_ptr->mng_features != 0) {
        png_warning(png_ptr, "MNG features are not allowed in a PNG datastream");
        png_ptr->mng_features = 0;
    }
    png_write_IHDR(png_ptr, info_ptr->width, info_ptr->height,
                   info_ptr->bit_depth, info_ptr->color_type,
                   info_ptr->compression_type, info_ptr->filter_type,
                   info_ptr->interlace_type);
    if ((info_ptr->field_7e & 0x8008u) == 0x0008u &&
        (info_ptr->valid & 0x0001u) != 0)
        png_write_gAMA_fixed(png_ptr, info_ptr->gamma_fixed);
    if ((info_ptr->field_7e & 0x8000u) == 0) {
        if ((info_ptr->valid & 0x1000u) != 0) {
            if ((info_ptr->valid & 0x0800u) != 0)
                png_app_warning(png_ptr,
                                "profile matches sRGB but writing iCCP instead");
            png_write_iCCP(png_ptr, info_ptr->icc_name, info_ptr->icc_profile);
        } else if ((info_ptr->valid & 0x0800u) != 0) {
            png_write_sRGB(png_ptr, info_ptr->field_7c);
        }
    }
    if ((info_ptr->valid & 0x0002u) != 0)
        png_write_sBIT(png_ptr, info_ptr->sig_bit, info_ptr->color_type);
    if ((info_ptr->field_7e & 0x8010u) == 0x0010u &&
        (info_ptr->valid & 0x0004u) != 0)
        png_write_cHRM_fixed(png_ptr, info_ptr->chrm);
    write_unknown_chunks(png_ptr, info_ptr, 1);
    png_ptr->mode |= 0x400u;
}

void write_unknown_chunks(png_structp png_ptr, png_infop info_ptr, int where) {
    for (int32 i = 0; i < info_ptr->num_unknown_chunks; ++i) {
        png_unknown_chunk* chunk = &info_ptr->unknown_chunks[i];
        if ((chunk->location & where) == 0)
            continue;
        const int handle = png_handle_as_unknown(png_ptr, chunk);
        bool write = false;
        if (handle == 1) {
            write = false;
        } else if (handle == 3) {
            write = true;
        } else if ((chunk->name[3] & 0x20u) != 0) {
            write = true; // ancillary bit set
        } else if (handle == 0 && png_ptr->unknown_chunk_handling == 3) {
            write = true;
        }
        if (!write)
            continue;
        if (chunk->data == nullptr)
            png_warning(png_ptr, "Writing zero-length unknown chunk");
        png_write_chunk(png_ptr, chunk, chunk->data, chunk->size);
    }
}

void png_write_info(png_structp png_ptr, png_infop info_ptr) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    png_write_info_before_PLTE(png_ptr, info_ptr);
    if ((info_ptr->valid & 0x0008u) != 0) {
        png_write_PLTE(png_ptr, info_ptr->palette, info_ptr->num_palette);
    } else if (info_ptr->color_type == 3) {
        png_error(png_ptr, "Valid palette required for paletted images");
    }
    if ((info_ptr->valid & 0x0010u) != 0) {
        // Invert palette alpha in place when INVERT_ALPHA is set (quirk:
        // this mutates the caller's trans_alpha array, capped at 256).
        if ((png_ptr->transformations & 0x80000u) != 0 &&
            info_ptr->color_type == 3) {
            const int count =
                info_ptr->num_trans < 256 ? info_ptr->num_trans : 256;
            for (int i = 0; i < count; ++i)
                info_ptr->trans_alpha[i] =
                    static_cast<uint8>(~info_ptr->trans_alpha[i]);
        }
        png_write_tRNS(png_ptr, info_ptr->trans_alpha, info_ptr->num_trans,
                       reinterpret_cast<png_color_16*>(info_ptr->trans_color), info_ptr->color_type);
    }
    if ((info_ptr->valid & 0x0020u) != 0)
        png_write_bKGD(png_ptr, reinterpret_cast<png_color_16*>(info_ptr->background), info_ptr->color_type);
    if ((info_ptr->valid & 0x10000u) != 0)
        png_write_eXIf(png_ptr, info_ptr->exif, info_ptr->num_exif);
    if ((info_ptr->valid & 0x0040u) != 0)
        png_write_hIST(png_ptr, info_ptr->hist, info_ptr->num_palette);
    if ((info_ptr->valid & 0x0100u) != 0)
        png_write_oFFs(png_ptr, info_ptr->x_offset, info_ptr->y_offset,
                       info_ptr->offset_unit);
    if ((info_ptr->valid & 0x0400u) != 0)
        png_write_pCAL(png_ptr, info_ptr->pcal_purpose, info_ptr->pcal_x0,
                       info_ptr->pcal_x1, info_ptr->pcal_type,
                       info_ptr->pcal_nparams, info_ptr->pcal_params,
                       info_ptr->pcal_units);
    if ((info_ptr->valid & 0x4000u) != 0)
        png_write_sCAL_s(png_ptr, info_ptr->scal_unit, info_ptr->scal_width,
                         info_ptr->scal_height);
    if ((info_ptr->valid & 0x0080u) != 0)
        png_write_pHYs(png_ptr, info_ptr->x_pixels_per_unit,
                       info_ptr->y_pixels_per_unit, info_ptr->pixel_unit);
    if ((info_ptr->valid & 0x0200u) != 0) {
        png_write_tIME(png_ptr, &info_ptr->mod_time);
        png_ptr->mode |= 0x200u;
    }
    if ((info_ptr->valid & 0x2000u) != 0) {
        auto* entries = static_cast<uint8*>(info_ptr->splt_palettes);
        for (int32 i = 0; i < info_ptr->num_splt; ++i)
            png_write_sPLT(png_ptr, entries + i * 0x20);
    }
    WriteTextEntries(png_ptr, info_ptr);
    write_unknown_chunks(png_ptr, info_ptr, 2);
}

void png_write_end(png_structp png_ptr, png_infop info_ptr) {
    if (png_ptr == nullptr)
        return;
    if ((png_ptr->mode & 0x0004u) == 0)
        png_error(png_ptr, "No IDATs written into file");
    if (png_ptr->palette_index_max > png_ptr->num_palette)
        png_benign_error(png_ptr,
                         "Wrote palette index exceeding num_palette");
    if (info_ptr != nullptr) {
        if ((info_ptr->valid & 0x0200u) != 0 &&
            (png_ptr->mode & 0x200u) == 0)
            png_write_tIME(png_ptr, &info_ptr->mod_time);
        WriteTextEntries(png_ptr, info_ptr);
        if ((info_ptr->valid & 0x10000u) != 0)
            png_write_eXIf(png_ptr, info_ptr->exif, info_ptr->num_exif);
        write_unknown_chunks(png_ptr, info_ptr, 8);
    }
    png_ptr->mode |= 0x0008u;
    png_write_IEND(png_ptr);
}

void png_convert_from_struct_tm(png_time* ptime, const std::tm* ttime) {
    ptime->year = static_cast<uint16>(ttime->tm_year + 1900);
    ptime->month = static_cast<uint8>(ttime->tm_mon + 1);
    ptime->day = static_cast<uint8>(ttime->tm_mday);
    ptime->hour = static_cast<uint8>(ttime->tm_hour);
    ptime->minute = static_cast<uint8>(ttime->tm_min);
    ptime->second = static_cast<uint8>(ttime->tm_sec);
}

void png_convert_from_time_t(png_time* ptime, std::time_t ttime) {
    // Original dereferences gmtime's result unchecked (inlined convert).
    png_convert_from_struct_tm(ptime, std::gmtime(&ttime));
}

png_structp png_create_write_struct(png_const_charp user_png_ver,
                                    png_voidp error_ptr,
                                    png_error_ptr error_fn,
                                    png_error_ptr warning_fn) {
    png_structp png_ptr = png_create_png_struct(
        user_png_ver, error_ptr, error_fn, warning_fn, nullptr, nullptr,
        nullptr);
    if (png_ptr != nullptr)
        InitWriteStruct(png_ptr);
    return png_ptr;
}

png_structp png_create_write_struct_2(png_const_charp user_png_ver,
                                      png_voidp error_ptr,
                                      png_error_ptr error_fn,
                                      png_error_ptr warning_fn,
                                      png_voidp mem_ptr,
                                      png_voidp malloc_fn,
                                      png_voidp free_fn) {
    png_structp png_ptr = png_create_png_struct(
        user_png_ver, error_ptr, error_fn, warning_fn, mem_ptr, malloc_fn,
        free_fn);
    if (png_ptr != nullptr)
        InitWriteStruct(png_ptr);
    return png_ptr;
}

void png_write_rows(png_structp png_ptr, png_bytep* row, uint32 num_rows) {
    if (png_ptr == nullptr)
        return;
    while (num_rows != 0) {
        png_write_row(png_ptr, *row++);
        --num_rows;
    }
}

void png_write_row(png_structp png_ptr, png_const_bytep row) {
    if (png_ptr == nullptr)
        return;
    if (png_ptr->row_number == 0 && png_ptr->pass == 0) {
        if ((png_ptr->mode & 0x400u) == 0)
            png_error(png_ptr,
                      "png_write_info was never called before png_write_row");
        png_write_start_row(png_ptr);
    }
    if (png_ptr->interlace_type != 0 &&
        (png_ptr->transformations & 0x2u) != 0 && png_ptr->pass <= 6) {
        // Adam7 pass row selection, TERAMATI jump table at 0x717e50.
        const uint32 rn = png_ptr->row_number;
        bool write = false;
        switch (png_ptr->pass) {
        case 0: write = (rn & 7u) == 0; break;
        case 1: write = (rn & 7u) == 0 && png_ptr->width > 4; break;
        case 2: write = (rn & 7u) == 4; break;
        case 3: write = (rn & 3u) == 0 && png_ptr->width > 2; break;
        case 4: write = (rn & 3u) == 2; break;
        case 5: write = (rn & 1u) == 0 && png_ptr->width > 1; break;
        case 6: write = (rn & 1u) != 0; break;
        }
        if (!write) {
            png_write_finish_row(png_ptr);
            return;
        }
    }
    png_row_info row_info;
    row_info.width = png_ptr->usr_width;
    row_info.color_type = png_ptr->color_type;
    row_info.bit_depth = png_ptr->bit_depth;
    row_info.channels = png_ptr->channels;
    row_info.pixel_depth =
        static_cast<uint8>(png_ptr->bit_depth * png_ptr->channels);
    const uint32 pixel_bits = row_info.pixel_depth;
    if ((pixel_bits & 0xf8u) >= 8u)
        row_info.rowbytes =
            static_cast<std::size_t>(pixel_bits >> 3) * row_info.width;
    else
        row_info.rowbytes =
            (static_cast<std::size_t>(row_info.width) * pixel_bits + 7u) >> 3;
    std::memcpy(png_ptr->row_buf + 1, row, row_info.rowbytes);
    if (png_ptr->interlace_type != 0 && png_ptr->pass <= 5 &&
        (png_ptr->transformations & 0x2u) != 0) {
        png_do_write_interlace(&row_info, png_ptr->row_buf + 1);
        if (row_info.width == 0) {
            png_write_finish_row(png_ptr);
            return;
        }
    }
    if (png_ptr->transformations != 0)
        png_do_write_transformations(png_ptr, &row_info);
    if (row_info.pixel_depth != png_ptr->pixel_depth ||
        row_info.pixel_depth != png_ptr->usr_pixel_depth)
        png_error(png_ptr, "internal write transform logic error");
    // Intra-pixel differencing (MNG filter type 0x40), TERAMATI inlined:
    // colour components become differences from the alpha/gray component.
    if ((png_ptr->mng_features & 0x4u) != 0 && png_ptr->filter_type == 0x40 &&
        (row_info.color_type & 0x2u) != 0) {
        png_bytep rp = png_ptr->row_buf + 1;
        const uint32 width = row_info.width;
        if (row_info.bit_depth == 16 && width != 0) {
            const uint32 step = row_info.color_type == 2 ? 6 : 8;
            if (row_info.color_type == 2 || row_info.color_type == 6) {
                for (uint32 i = 0; i < width; ++i, rp += step) {
                    auto get16 = [&](int off) {
                        return static_cast<uint16>((rp[off] << 8) | rp[off + 1]);
                    };
                    const uint16 g = get16(2);
                    const uint16 r = static_cast<uint16>(get16(0) - g);
                    const uint16 b = static_cast<uint16>(get16(4) - g);
                    rp[0] = static_cast<uint8>(r >> 8);
                    rp[1] = static_cast<uint8>(r);
                    rp[4] = static_cast<uint8>(b >> 8);
                    rp[5] = static_cast<uint8>(b);
                }
            }
        } else if (row_info.bit_depth == 8 && width != 0) {
            const uint32 step = row_info.color_type == 2 ? 3 : 4;
            if (row_info.color_type == 2 || row_info.color_type == 6) {
                for (uint32 i = 0; i < width; ++i, rp += step) {
                    rp[0] = static_cast<uint8>(rp[0] - rp[1]);
                    rp[2] = static_cast<uint8>(rp[2] - rp[1]);
                }
            }
        }
    }
    if (row_info.color_type == 3 && png_ptr->palette_index_max >= 0)
        png_do_check_palette_indexes(png_ptr, &row_info);
    png_write_find_filter(png_ptr, &row_info);
    if (png_ptr->write_status_fn != nullptr)
        png_ptr->write_status_fn(png_ptr, png_ptr->row_number, png_ptr->pass);
}

void png_write_image(png_structp png_ptr, png_bytep* image) {
    if (png_ptr == nullptr)
        return;
    const int passes = png_set_interlace_handling(png_ptr);
    for (int pass = 0; pass < passes; ++pass)
        for (uint32 row = 0; row < png_ptr->height; ++row)
            png_write_row(png_ptr, image[row]);
}

void png_set_flush(png_structp png_ptr, int nrows) {
    if (png_ptr != nullptr)
        png_ptr->flush_rows = nrows < 0 ? 0 : nrows;
}

void png_write_flush(png_structp png_ptr) {
    if (png_ptr == nullptr || png_ptr->row_number >= png_ptr->num_rows)
        return;
    png_compress_IDAT(png_ptr, nullptr, 0, 2);
    png_ptr->field_2d4 = 0;
    png_flush(png_ptr);
}

void png_destroy_write_struct(png_structp* png_ptr_ptr, png_infop* info_ptr_ptr) {
    if (png_ptr_ptr == nullptr || *png_ptr_ptr == nullptr)
        return;
    png_structp png_ptr = *png_ptr_ptr;
    png_destroy_info_struct(png_ptr, info_ptr_ptr);
    *png_ptr_ptr = nullptr;
    if ((png_ptr->flags & 0x2u) != 0)
        deflateEnd(png_ptr->zstream);
    png_free_buffer_list(png_ptr, &png_ptr->buffer_list);
    png_free(png_ptr, png_ptr->row_buf);
    png_free(png_ptr, png_ptr->prev_row);
    png_ptr->row_buf = nullptr;
    png_free(png_ptr, png_ptr->filtered_row);
    png_free(png_ptr, png_ptr->filtered_row2);
    png_ptr->prev_row = nullptr;
    png_ptr->filtered_row = nullptr;
    png_ptr->filtered_row2 = nullptr;
    png_free(png_ptr, png_ptr->field_400);
    png_ptr->field_400 = nullptr;
    png_destroy_png_struct(png_ptr);
}

void png_set_filter(png_structp png_ptr, int method, int filters) {
    if (png_ptr == nullptr)
        return;
    if (method != 0 &&
        !(method == 0x40 && (png_ptr->mng_features & 0x4u) != 0))
        png_error(png_ptr, "Unknown custom filter method");
    int do_filter;
    switch (filters & 0xff) {
    case 0: do_filter = 0x08; break;
    case 1: do_filter = 0x10; break;
    case 2: do_filter = 0x20; break;
    case 3: do_filter = 0x40; break;
    case 4: do_filter = 0x80; break;
    case 5:
    case 6:
    case 7:
        png_app_error(png_ptr, "Unknown row filter for method 0");
        do_filter = 0x08;
        break;
    default: do_filter = filters; break;
    }
    png_ptr->do_filter = static_cast<uint8>(do_filter);
    if (png_ptr->row_buf == nullptr) {
        png_ptr->do_filter = static_cast<uint8>(filters);
        return;
    }
    int adj = filters;
    if (png_ptr->height == 1)
        adj &= ~0xe0;
    if (png_ptr->width == 1)
        adj &= ~0x2e;
    if ((adj & 0xe0) != 0 && png_ptr->prev_row == nullptr) {
        png_app_warning(
            png_ptr, "png_set_filter: UP/AVG/PAETH cannot be added after start");
        adj &= ~0xe0;
    }
    const int filter_count = ((adj >> 4) & 1) + ((adj >> 5) & 1) +
                             ((adj >> 6) & 1) + ((adj >> 7) & 1);
    const uint32 pixel_bits =
        static_cast<uint32>(png_ptr->bit_depth) * png_ptr->channels;
    std::size_t rowbytes;
    if (pixel_bits >= 8)
        rowbytes = static_cast<std::size_t>(pixel_bits >> 3) * png_ptr->width;
    else
        rowbytes = (static_cast<std::size_t>(png_ptr->width) * pixel_bits + 7u) >> 3;
    const std::size_t buf_size = rowbytes + 1;
    if (png_ptr->filtered_row == nullptr) {
        png_ptr->filtered_row =
            static_cast<png_bytep>(png_malloc(png_ptr, buf_size));
        if (filter_count >= 2 && png_ptr->filtered_row2 == nullptr)
            png_ptr->filtered_row2 =
                static_cast<png_bytep>(png_malloc(png_ptr, buf_size));
    } else if (filter_count >= 2 && png_ptr->filtered_row2 == nullptr) {
        png_ptr->filtered_row2 =
            static_cast<png_bytep>(png_malloc(png_ptr, buf_size));
    }
    png_ptr->do_filter = static_cast<uint8>(adj);
}

// TERAMATI: both are a bare `ret` (4 bytes) in this build; the filter
// heuristics API is compiled out.
void png_set_filter_heuristics(png_structp, int, int, const double*,
                               const double*) {}
void png_set_filter_heuristics_fixed(png_structp, int, int, const int32*,
                                     const int32*) {}

void png_set_compression_level(png_structp png_ptr, int level) {
    if (png_ptr != nullptr)
        png_ptr->compression_level = level;
}
void png_set_compression_mem_level(png_structp png_ptr, int mem_level) {
    if (png_ptr != nullptr)
        png_ptr->compression_mem_level = mem_level;
}
void png_set_compression_strategy(png_structp png_ptr, int strategy) {
    if (png_ptr != nullptr) {
        png_ptr->compression_strategy = strategy;
        png_ptr->flags |= 0x1u;
    }
}
void png_set_compression_window_bits(png_structp png_ptr, int window_bits) {
    if (png_ptr != nullptr)
        png_ptr->compression_window_bits = ClampWindowBits(png_ptr, window_bits);
}
void png_set_compression_method(png_structp png_ptr, int method) {
    if (png_ptr != nullptr) {
        if (method != 8)
            png_warning(png_ptr,
                        "Only compression method 8 is supported by PNG");
        png_ptr->compression_method = method; // stored anyway (quirk)
    }
}
void png_set_text_compression_level(png_structp png_ptr, int level) {
    if (png_ptr != nullptr)
        png_ptr->text_compression_level = level;
}
void png_set_text_compression_mem_level(png_structp png_ptr, int mem_level) {
    if (png_ptr != nullptr)
        png_ptr->text_compression_mem_level = mem_level;
}
void png_set_text_compression_strategy(png_structp png_ptr, int strategy) {
    if (png_ptr != nullptr)
        png_ptr->text_compression_strategy = strategy;
}
void png_set_text_compression_window_bits(png_structp png_ptr, int window_bits) {
    if (png_ptr != nullptr)
        png_ptr->text_compression_window_bits =
            ClampWindowBits(png_ptr, window_bits);
}
void png_set_text_compression_method(png_structp png_ptr, int method) {
    if (png_ptr != nullptr) {
        if (method != 8)
            png_warning(png_ptr,
                        "Only compression method 8 is supported by PNG");
        png_ptr->text_compression_method = method;
    }
}
void png_set_write_status_fn(png_structp png_ptr, png_write_status_ptr fn) {
    if (png_ptr != nullptr)
        png_ptr->write_status_fn = fn;
}
void png_set_write_user_transform_fn(png_structp png_ptr,
                                     png_user_transform_ptr fn) {
    if (png_ptr != nullptr) {
        png_ptr->user_transform_fn = fn;
        png_ptr->transformations |= 0x100000u;
    }
}

void png_write_png(png_structp png_ptr, png_infop info_ptr, int transforms,
                   png_voidp /*params*/) {
    if (png_ptr == nullptr || info_ptr == nullptr)
        return;
    if ((info_ptr->valid & 0x8000u) == 0) {
        png_app_error(png_ptr, "no rows for png_write_image to write");
        return;
    }
    png_write_info(png_ptr, info_ptr);
    if ((transforms & 0x0020) != 0)
        png_set_invert_mono(png_ptr);
    if ((transforms & 0x0040) != 0 && (info_ptr->valid & 0x0002u) != 0)
        png_set_shift(png_ptr, info_ptr->sig_bit);
    if ((transforms & 0x0004) != 0)
        png_set_packing(png_ptr);
    if ((transforms & 0x0100) != 0)
        png_set_swap_alpha(png_ptr);
    if ((transforms & 0x1800) != 0) {
        if ((transforms & 0x1000) != 0) {
            if ((transforms & 0x0800) != 0)
                png_app_error(
                    png_ptr,
                    "PNG_TRANSFORM_STRIP_FILLER: BEFORE+AFTER not supported");
            // Batch55: arg 2 = filler before (bit 0x80
            // clear), 1 = after (bit set); pola L18/L19.
            png_set_filler(png_ptr, 0, 2);
        } else {
            png_set_filler(png_ptr, 0, 1);
        }
    }
    if ((transforms & 0x0080) != 0)
        png_set_bgr(png_ptr);
    if ((transforms & 0x0200) != 0)
        png_set_swap(png_ptr);
    if ((transforms & 0x0008) != 0)
        png_set_packswap(png_ptr);
    if ((transforms & 0x0400) != 0)
        png_set_invert_alpha(png_ptr);
    const int passes = png_set_interlace_handling(png_ptr);
    for (int pass = 0; pass < passes; ++pass)
        for (uint32 row = 0; row < png_ptr->height; ++row)
            png_write_row(png_ptr, info_ptr->row_pointers[row]);
    png_write_end(png_ptr, info_ptr);
}

int png_image_write_init(png_image* image) {
    png_structp png_ptr = png_create_png_struct(
        "1.6.34", image, png_safe_error, png_safe_warning, nullptr, nullptr,
        nullptr);
    if (png_ptr != nullptr) {
        InitWriteStruct(png_ptr);
        png_infop info_ptr = png_create_info_struct(png_ptr);
        if (info_ptr != nullptr) {
            auto* control = static_cast<png_image_control*>(
                png_malloc_warn(png_ptr, 0x30));
            if (control != nullptr) {
                std::memset(control, 0, sizeof(*control));
                control->png_ptr = png_ptr;
                control->info_ptr = info_ptr;
                control->for_write = 1;
                image->opaque = control;
                return 1;
            }
            png_destroy_info_struct(png_ptr, &info_ptr);
        }
        png_destroy_write_struct(&png_ptr, nullptr);
    }
    return png_image_error(image, "png_image_write_: out of memory");
}

int png_image_write_to_memory(png_image* image, void* memory,
                              std::size_t* memory_bytes, int convert_to_8bit,
                              const void* buffer, int32 row_stride,
                              const void* colormap) {
    if (image == nullptr)
        return 0;
    if (image->version != 1)
        return png_image_error(
            image, "png_image_write_to_memory: incorrect PNG_IMAGE_VERSION");
    if (memory_bytes == nullptr || buffer == nullptr)
        return png_image_error(image,
                               "png_image_write_to_memory: invalid argument");
    if (memory == nullptr)
        *memory_bytes = 0;
    if (png_image_write_init(image) == 0)
        return 0;
    png_image_write_control control{};
    control.image = image;
    control.buffer = static_cast<png_const_bytep>(buffer);
    control.row_stride = row_stride;
    control.colormap = static_cast<png_const_bytep>(colormap);
    control.convert_to_8bit = convert_to_8bit;
    control.memory = static_cast<png_bytep>(memory);
    control.memory_bytes = *memory_bytes;
    control.output_bytes = 0;
    int result = png_safe_execute(image, png_image_write_memory, &control);
    png_image_free(image);
    if (result != 0) {
        if (memory != nullptr && control.output_bytes > *memory_bytes)
            result = 0;
        *memory_bytes = control.output_bytes;
    }
    return result;
}

int png_image_write_memory(png_voidp arg) {
    auto* control = static_cast<png_image_write_control*>(arg);
    png_set_write_fn(control->image->opaque->png_ptr, control,
                     image_memory_write, image_memory_flush);
    return png_image_write_main(control);
}

int png_image_write_to_stdio(png_image* image, std::FILE* file,
                             int convert_to_8bit, const void* buffer,
                             int32 row_stride, const void* colormap) {
    if (image == nullptr)
        return 0;
    if (image->version != 1)
        return png_image_error(
            image, "png_image_write_to_stdio: incorrect PNG_IMAGE_VERSION");
    if (file == nullptr || buffer == nullptr)
        return png_image_error(image,
                               "png_image_write_to_stdio: invalid argument");
    if (png_image_write_init(image) == 0)
        return 0;
    image->opaque->png_ptr->io_ptr = file;
    png_image_write_control control{};
    control.image = image;
    control.buffer = static_cast<png_const_bytep>(buffer);
    control.row_stride = row_stride;
    control.colormap = static_cast<png_const_bytep>(colormap);
    control.convert_to_8bit = convert_to_8bit;
    const int result = png_safe_execute(image, png_image_write_main, &control);
    png_image_free(image);
    return result;
}

int png_image_write_to_file(png_image* image, const char* file_name,
                            int convert_to_8bit, const void* buffer,
                            int32 row_stride, const void* colormap) {
    if (image == nullptr)
        return 0;
    if (image->version != 1)
        return png_image_error(
            image, "png_image_write_to_file: incorrect PNG_IMAGE_VERSION");
    if (file_name == nullptr || buffer == nullptr)
        return png_image_error(image,
                               "png_image_write_to_file: invalid argument");
    std::FILE* file = std::fopen(file_name, "wb");
    if (file == nullptr)
        return png_image_error(image, std::strerror(errno));
    if (png_image_write_to_stdio(image, file, convert_to_8bit, buffer,
                                 row_stride, colormap) == 0) {
        std::fclose(file);
        std::remove(file_name);
        return 0;
    }
    int saved_errno = 0;
    if (std::fflush(file) != 0 || std::ferror(file) != 0) {
        saved_errno = errno;
    } else if (std::fclose(file) != 0) {
        saved_errno = errno;
        file = nullptr;
    }
    if (saved_errno != 0) {
        if (file != nullptr)
            std::fclose(file);
        std::remove(file_name);
        return png_image_error(image, std::strerror(saved_errno));
    }
    return 1;
}

void image_memory_write(png_structp png_ptr, png_bytep data, std::size_t size) {
    auto* control =
        static_cast<png_image_write_control*>(png_ptr->io_ptr);
    if (~control->output_bytes < size)
        png_error(png_ptr, "png_image_write_to_memory: PNG too big");
    if (size != 0) {
        if (control->memory_bytes >= control->output_bytes + size)
            std::memcpy(control->memory + control->output_bytes, data, size);
        control->output_bytes += size;
    }
}

void image_memory_flush(png_structp) {}

int png_image_write_main(png_voidp arg) {
    auto* control = static_cast<png_image_write_control*>(arg);
    png_image* image = control->image;
    png_structp png_ptr = image->opaque->png_ptr;
    png_infop info_ptr = image->opaque->info_ptr;
    const uint32 format = image->format;
    // Format bits TERAMATI: 0x01 alpha, 0x02 colour, 0x04 linear (16-bit),
    // 0x08 colour-map, 0x10 BGR, 0x20 alpha-first.
    const bool colormap = (format & 0x08u) != 0;
    const bool linear16 = !colormap && (format & 0x04u) != 0;
    const bool write_16bit = linear16 && control->convert_to_8bit == 0;
    png_set_benign_errors(png_ptr, 0);
    const uint32 channels = colormap ? 1u : (format & 0x3u) + 1u;
    if (image->width > 0x7fffffffu / channels)
        png_error(png_ptr, "image row stride too large");
    const uint32 min_stride = channels * image->width;
    if (control->row_stride == 0)
        control->row_stride = static_cast<int32>(min_stride);
    const uint32 abs_stride = control->row_stride < 0
                                  ? static_cast<uint32>(-control->row_stride)
                                  : static_cast<uint32>(control->row_stride);
    if (abs_stride < min_stride)
        png_error(png_ptr, "supplied row stride too small");
    if (image->height > 0xffffffffu / min_stride)
        png_error(png_ptr, "memory image too large");

    if (colormap) {
        if (control->colormap == nullptr || image->colormap_entries == 0)
            png_error(png_ptr, "no color-map for color-mapped image");
        const uint32 entries = image->colormap_entries;
        const int bit_depth = entries > 16 ? 8 : entries > 4 ? 4
                              : entries > 2  ? 2
                                             : 1;
        png_set_IHDR(png_ptr, info_ptr, image->width, image->height,
                     bit_depth, 3, 0, 0, 0);
        // Convert the colour-map to an 8-bit palette + tRNS alpha.
        uint8 palette[256 * 3] = {};
        uint8 trans[256];
        std::memset(trans, 0xff, sizeof(trans));
        const uint32 capped = entries < 256 ? entries : 256;
        const uint32 entry_channels = (format & 0x3u) + 1u;
        const bool has_alpha = (format & 0x01u) != 0;
        const bool has_colour = (format & 0x02u) != 0;
        const bool alpha_first = (format & 0x20u) != 0;
        const bool bgr = (format & 0x10u) != 0;
        const bool linear = (format & 0x04u) != 0;
        int num_trans = 0;
        for (uint32 i = 0; i < capped; ++i) {
            // Logical components: [alpha], gray | r,g,b.
            uint16 comp[4] = {0, 0, 0, 0};
            uint8 comp8[4] = {0, 0, 0, 0};
            const uint32 colour_channels = has_colour ? 3u : 1u;
            for (uint32 c = 0; c < entry_channels; ++c) {
                uint32 logical;
                if (has_alpha && alpha_first)
                    logical = c == 0 ? 0 : c; // alpha, then colours at 1..
                else if (has_alpha)
                    logical = c == entry_channels - 1 ? 0 : c + 1;
                else
                    logical = c + 1;
                if (has_colour && bgr && logical >= 1 && logical <= 3)
                    logical = 4 - logical; // swap r/b (1<->3)
                if (linear) {
                    const png_const_bytep p =
                        control->colormap + (i * entry_channels + c) * 2;
                    comp[logical] =
                        static_cast<uint16>(p[0] | (p[1] << 8));
                } else {
                    comp8[logical] =
                        control->colormap[i * entry_channels + c];
                }
            }
            uint8 alpha8 = 0xff;
            if (linear) {
                if (has_alpha)
                    alpha8 = Alpha16To8(comp[0]);
                for (uint32 c = 0; c < colour_channels; ++c) {
                    const uint16 v = comp[1 + c];
                    const uint8 out = has_alpha
                                          ? UnpremultiplyGamma16(v, comp[0])
                                          : Gamma16(v);
                    if (has_colour)
                        palette[i * 3 + c] = out;
                    else
                        palette[i * 3 + 0] = palette[i * 3 + 1] =
                            palette[i * 3 + 2] = out;
                }
            } else {
                if (has_alpha)
                    alpha8 = comp8[0];
                for (uint32 c = 0; c < colour_channels; ++c) {
                    const uint8 out = comp8[1 + c];
                    if (has_colour)
                        palette[i * 3 + c] = out;
                    else
                        palette[i * 3 + 0] = palette[i * 3 + 1] =
                            palette[i * 3 + 2] = out;
                }
            }
            trans[i] = alpha8;
            if (alpha8 != 0xff)
                num_trans = static_cast<int>(i) + 1;
        }
        png_set_PLTE(png_ptr, info_ptr, palette, static_cast<int>(capped));
        if (num_trans >= 1)
            png_set_tRNS(png_ptr, info_ptr, trans, num_trans, nullptr);
        image->colormap_entries = capped;
    } else {
        const int color_type =
            static_cast<int>(((format & 0x01u) << 2) | (format & 0x02u));
        png_set_IHDR(png_ptr, info_ptr, image->width, image->height,
                     write_16bit ? 16 : 8, color_type, 0, 0, 0);
    }

    if (write_16bit) {
        png_set_gAMA_fixed(png_ptr, info_ptr, 100000);
        if ((image->flags & 0x01u) == 0)
            png_set_cHRM_fixed(png_ptr, info_ptr, 31270, 32900, 64000, 33000,
                               30000, 60000, 15000, 6000);
    } else if ((image->flags & 0x01u) == 0) {
        png_set_sRGB(png_ptr, info_ptr, 0);
    } else {
        png_set_gAMA_fixed(png_ptr, info_ptr, 45455);
    }
    png_write_info(png_ptr, info_ptr);
    if (write_16bit)
        png_set_swap(png_ptr);

    uint32 remaining = format;
    if ((format & 0x10u) != 0) {
        if ((format & 0x0au) == 0x02u)
            png_set_bgr(png_ptr);
        remaining &= ~0x10u;
    }
    if ((format & 0x20u) != 0) {
        if (!colormap && (format & 0x01u) != 0)
            png_set_swap_alpha(png_ptr);
        remaining &= ~0x20u;
    }
    if (colormap && image->colormap_entries <= 16)
        png_set_packing(png_ptr);
    if (remaining >= 0x10u)
        png_error(png_ptr, "png_write_image: unsupported transformation");

    const int64 step = static_cast<int64>(control->row_stride)
                       << (linear16 ? 1 : 0);
    control->row_step = step;
    control->first_row = control->buffer;
    if (step < 0 && image->height != 0)
        control->first_row +=
            static_cast<int64>(image->height - 1) * (-step);

    if ((image->flags & 0x02u) != 0) { // FAST
        png_set_filter(png_ptr, 0, 0);
        png_ptr->compression_level = 3;
    }

    const bool converted =
        (!colormap && (format & 0x05u) == 0x05u) ||
        (!colormap && control->convert_to_8bit != 0);
    if (converted) {
        control->row_buf = static_cast<png_bytep>(
            png_malloc(png_ptr, png_get_rowbytes(png_ptr, info_ptr)));
        const int result = png_safe_execute(
            image, write_16bit ? png_write_image_16bit : png_write_image_8bit,
            control);
        png_free(png_ptr, control->row_buf);
        control->row_buf = nullptr;
        if (result == 0)
            return 0;
    } else {
        png_const_bytep row = control->first_row;
        for (uint32 i = 0; i < image->height; ++i) {
            png_write_row(png_ptr, row);
            row += step;
        }
    }
    png_write_end(png_ptr, info_ptr);
    return 1;
}

int png_write_image_16bit(png_voidp arg) {
    auto* control = static_cast<png_image_write_control*>(arg);
    png_image* image = control->image;
    png_structp png_ptr = image->opaque->png_ptr;
    const uint32 format = image->format;
    if ((format & 0x01u) == 0)
        png_error(png_ptr, "png_write_image: internal call error");
    const uint32 colour_channels = (format & 0x02u) != 0 ? 3u : 1u;
    const uint32 channels = colour_channels + 1u;
    const uint32 alpha_index =
        (format & 0x20u) != 0 ? 0u : channels - 1u;
    auto* out = reinterpret_cast<uint16*>(control->row_buf);
    const uint8* in = control->first_row;
    for (uint32 y = 0; y < image->height; ++y) {
        const auto* src = reinterpret_cast<const uint16*>(in);
        for (uint32 x = 0; x < image->width; ++x) {
            const uint16* pixel = src + x * channels;
            uint16* dst = out + x * channels;
            const uint16 alpha = pixel[alpha_index];
            dst[alpha_index] = alpha;
            const uint32 inv =
                (alpha == 0 || alpha == 0xffff)
                    ? 0
                    : ((alpha >> 1) | 0x7fff8000u) / alpha;
            for (uint32 c = 0; c < channels; ++c) {
                if (c == alpha_index)
                    continue;
                const uint16 comp = pixel[c];
                if (comp >= alpha)
                    dst[c] = 0xffff;
                else if (alpha == 0xffff || comp == 0)
                    dst[c] = comp;
                else
                    dst[c] = static_cast<uint16>(
                        (inv * comp + 0x4000u) >> 15);
            }
        }
        png_write_row(png_ptr, control->row_buf);
        // TERAMATI quirk: row advance truncates the step to its low
        // 16 bits (ubfx #1,#15 then <<1), breaking huge/negative strides
        // on this converted path.
        in += static_cast<uint16>(control->row_step) & 0xfffeu;
    }
    return 1;
}

int png_write_image_8bit(png_voidp arg) {
    auto* control = static_cast<png_image_write_control*>(arg);
    png_image* image = control->image;
    png_structp png_ptr = image->opaque->png_ptr;
    const uint32 format = image->format;
    const uint32 colour_channels = (format & 0x02u) != 0 ? 3u : 1u;
    const bool has_alpha = (format & 0x01u) != 0;
    const uint32 channels = colour_channels + (has_alpha ? 1u : 0u);
    const uint32 alpha_index =
        (format & 0x20u) != 0 ? 0u : channels - 1u;
    const uint8* in = control->first_row;
    for (uint32 y = 0; y < image->height; ++y) {
        const auto* src = reinterpret_cast<const uint16*>(in);
        for (uint32 x = 0; x < image->width; ++x) {
            const uint16* pixel = src + x * channels;
            uint8* dst = control->row_buf + x * channels;
            if (!has_alpha) {
                for (uint32 c = 0; c < channels; ++c)
                    dst[c] = Gamma16(pixel[c]);
            } else {
                const uint16 alpha = pixel[alpha_index];
                dst[alpha_index] = Alpha16To8(alpha);
                for (uint32 c = 0; c < channels; ++c) {
                    if (c != alpha_index)
                        dst[c] = UnpremultiplyGamma16(pixel[c], alpha);
                }
            }
        }
        png_write_row(png_ptr, control->row_buf);
        in += static_cast<uint16>(control->row_step) & 0xfffeu; // quirk, above
    }
    return 1;
}

} // extern "C"
