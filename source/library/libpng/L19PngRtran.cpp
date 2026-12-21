// L19_libpng: pngrtran.c + pngtrans.c, 46 functions.
// Reimplemented from arm64 disassembly (addresses in comments).
// TERAMATI = read directly from disassembly/DWARF; INFERENSI = naming of
// constants/flags; BELUM TERBUKTI = not exercised on device.
// Row data convention (TERAMATI): png->row_buf[0] is the filter byte,
// pixel data starts at row_buf+1 in png_do_read_transformations.

#include "L19PngRtran.h"

#include <cmath>
#include <cstring>

namespace {

using namespace l19;

constexpr const char* kInvalidAfter =
    "invalid after png_start_read_image or png_read_update_info";

// pngrtran setters: NULL is a no-op; flags bit 6 (0x40) is an app error
// (tail call, no state change); otherwise flags |= 0x4000. TERAMATI.
bool rtran_begin(Png* png) {
    if (png == nullptr)
        return false;
    if (png->flags & 0x40) {
        png_app_error(png, kInvalidAfter);
        return false;
    }
    png->flags |= 0x4000;
    return true;
}
void rtran_set(Png* png, uint32_t bits) {
    if (rtran_begin(png))
        png->transformations |= bits;
}

// Inlined png_fixed conversion used by png_set_gamma/png_set_alpha_mode:
// 0 < d < 128 scales by 100000, then floor(d + 0.5); range check is
// against +/-2147483647.0. TERAMATI (constants 128.0, 100000.0).
bool fixed_from_double(double d, int32_t* out) {
    if (d < 128.0 && d > 0.0)
        d *= 100000.0;
    d = std::floor(d + 0.5);
    if (d > 2147483647.0 || d < -2147483647.0)
        return false;
    *out = static_cast<int32_t>(d);
    return true;
}

// div255 as compiled: t += 0x80; t += (t >> 8) & 0xff; t >> 8. TERAMATI.
uint32_t div255(uint32_t t) {
    t += 0x80;
    t += (t >> 8) & 0xff;
    return t >> 8;
}
// div65535 as compiled: t += 0x8000; t += t >> 16; result t >> 16.
uint32_t div65535(uint32_t t) {
    t += 0x8000;
    t += t >> 16;
    return t >> 16;
}
uint16_t get16(const uint8_t* p) {
    return static_cast<uint16_t>((p[0] << 8) | p[1]);
}
void put16(uint8_t* p, uint32_t v) {
    p[0] = static_cast<uint8_t>(v >> 8);
    p[1] = static_cast<uint8_t>(v);
}
// gamma_16 tables: table[lo >> gamma_shift][hi]. TERAMATI.
uint16_t gamma16_lookup(uint16_t** table, int shift, const uint8_t* p) {
    return table[p[1] >> shift][p[0]];
}
void gamma16_apply(uint16_t** table, int shift, uint8_t* p) {
    put16(p, gamma16_lookup(table, shift, p));
}
// Rowbytes from pixel depth, as compiled in several places:
// (pd & 0xf8) >= 8 ? ((pd & mask) >> 3) * width
//                  : ((pd & mask) * width + 7) >> 3. TERAMATI.
std::size_t rowbytes_for(uint32_t pixel_depth, uint32_t mask, uint32_t width) {
    uint32_t pd = pixel_depth & mask;
    if ((pixel_depth & 0xf8) >= 8)
        return static_cast<std::size_t>(pd >> 3) * width;
    return (static_cast<std::size_t>(pd) * width + 7) >> 3;
}

} // namespace

extern "C" {

// 0x298FA8 png_set_crc_action: crit/ancillary action codes 1..5 map to
// flag bit pairs 0xc00 (crit) and 0x300 (ancillary); 5 = no change,
// 2 (crit) warns first, anything else clears the pair. TERAMATI.
void png_set_crc_action(Png* png, int crit_action, int ancil_action) {
    if (png == nullptr)
        return;
    switch (crit_action) {
    case 2:
        png_warning(png, "Can't discard critical data on CRC error");
        png->flags &= ~0xc00u;
        break;
    case 3:
        png->flags = (png->flags & ~0xc00u) | 0x400;
        break;
    case 4:
        png->flags |= 0xc00;
        break;
    case 5:
        break;
    default:
        png->flags &= ~0xc00u;
        break;
    }
    switch (ancil_action) {
    case 1:
        png->flags = (png->flags & ~0x300u) | 0x200;
        break;
    case 2:
        png->flags &= ~0x300u;
        break;
    case 3:
        png->flags = (png->flags & ~0x300u) | 0x100;
        break;
    case 4:
        png->flags |= 0x300;
        break;
    case 5:
        break;
    default:
        png->flags &= ~0x300u;
        break;
    }
}

// 0x29907C png_set_background_fixed. TERAMATI masks below.
void png_set_background_fixed(Png* png, const Color16* background,
                              int background_gamma_type, int need_expand,
                              int32_t background_gamma) {
    if (!rtran_begin(png))
        return;
    if (background == nullptr)
        return;
    if (background_gamma_type == 0) {
        png_warning(png, "Application must supply a known background gamma");
        return;
    }
    png->flags &= ~0x2000u;
    uint32_t masked = png->transformations & 0xff7bff7fu;
    png->transformations = masked | 0x40080;
    png->background = *background;
    png->background_gamma = background_gamma;
    png->background_gamma_type = static_cast<uint8_t>(background_gamma_type);
    if (need_expand)
        png->transformations = masked | 0x40180;
    else
        png->transformations &= 0xff7ffeffu;
}

// 0x299114 png_set_background: png_fixed first (even for NULL png),
// then the fixed body inlined. TERAMATI.
void png_set_background(Png* png, const Color16* background,
                        int background_gamma_type, int need_expand,
                        double background_gamma) {
    int32_t fixed = png_fixed(png, background_gamma, "png_set_background");
    png_set_background_fixed(png, background, background_gamma_type,
                             need_expand, fixed);
}

// 0x299204 / 0x299234 / 0x299264: transformation bits. TERAMATI.
void png_set_scale_16(Png* png) { rtran_set(png, 0x4000000); }
void png_set_strip_16(Png* png) { rtran_set(png, 0x400); }
void png_set_strip_alpha(Png* png) { rtran_set(png, 0x40000); }

// 0x299294 png_set_alpha_mode_fixed.
// Output gamma: -2/-50000 -> 151724, -1/-100000 -> 220000 with
// flags |= 0x5000, else must be in [1000, 10000256]. TERAMATI.
void png_set_alpha_mode_fixed(Png* png, int mode, int32_t output_gamma) {
    if (!rtran_begin(png))
        return;
    int32_t gamma = 151724;
    if (output_gamma == -1 || output_gamma == -100000) {
        png->flags |= 0x5000;
        gamma = 220000;
    } else if (output_gamma == -2 || output_gamma == -50000) {
        // keep default
    } else if (static_cast<uint32_t>(output_gamma - 1000) >= 0x989299u) {
        png_error(png, "output gamma out of expected range");
        return;
    } else {
        gamma = output_gamma;
    }
    int32_t reciprocal = png_reciprocal(gamma);
    int need_background = 1;
    switch (mode) {
    case 0:
        png->transformations &= ~0x800000u;
        png->flags &= ~0x2000u;
        need_background = 0;
        break;
    case 1:
        png->transformations &= ~0x800000u;
        gamma = 100000;
        png->flags &= ~0x2000u;
        break;
    case 2:
        png->transformations &= ~0x800000u;
        png->flags |= 0x2000;
        break;
    case 3:
        png->transformations |= 0x800000;
        png->flags &= ~0x2000u;
        break;
    default:
        png_error(png, "invalid alpha mode");
        return;
    }
    int32_t file_gamma = png->colorspace.gamma;
    if (file_gamma != 0) {
        png->screen_gamma = gamma;
    } else {
        file_gamma = reciprocal;
        png->colorspace.gamma = reciprocal;
        png->colorspace.flags |= 1;
        png->screen_gamma = gamma;
    }
    if (!need_background)
        return;
    // Composite on black background. The conflicting-background check
    // happens after the state is already mutated. TERAMATI quirk.
    uint32_t trans = png->transformations;
    png->background.gray = 0;
    png->background.index = 0;
    png->background.red = 0;
    png->background.green = 0;
    png->background.blue = 0;
    png->background_gamma = file_gamma;
    png->background_gamma_type = 2;
    png->transformations = trans & ~0x100u;
    if (trans & 0x80) {
        png_error(png, "conflicting calls to set alpha mode and background");
        return;
    }
    png->transformations |= 0x80;
}

// 0x299470 png_set_alpha_mode: inlined fixed conversion, tail call.
void png_set_alpha_mode(Png* png, int mode, double output_gamma) {
    int32_t fixed;
    if (!fixed_from_double(output_gamma, &fixed)) {
        png_fixed_error(png, "gamma value");
        return;
    }
    png_set_alpha_mode_fixed(png, mode, fixed);
}

// 0x29A004..0x29A144 simple transformation setters. Batch48:
// expand/palette_to_rgb/tRNS_to_alpha = 0x02001000 (bit25 tRNS
// + bit12 expand), expand_16 = 0x02001200. Bukti A/B batch47
// png direct0: orig trans=02001080 rev=20001080 (bit7 compose
// dari alpha-mode sama); konsumen rev sendiri menguji
// trans & 0x2000000 (L19 baris 630/830/1949), jadi konstanta
// lama 0x20001000 adalah nol ekstra -- bit29 tidak pernah
// dibaca siapa pun dan jalur tRNS-expand mati di rev.
void png_set_expand(Png* png) { rtran_set(png, 0x02001000); }
void png_set_palette_to_rgb(Png* png) { rtran_set(png, 0x02001000); }
void png_set_expand_gray_1_2_4_to_8(Png* png) { rtran_set(png, 0x1000); }
void png_set_tRNS_to_alpha(Png* png) { rtran_set(png, 0x02001000); }
void png_set_expand_16(Png* png) { rtran_set(png, 0x02001200); }
void png_set_gray_to_rgb(Png* png) { rtran_set(png, 0x5000); }

// 0x29A2C8 png_set_read_user_transform_fn: no NULL/app check. TERAMATI.
void png_set_read_user_transform_fn(Png* png, UserTransformFn fn) {
    png->read_user_transform_fn = fn;
    png->transformations |= 0x100000;
}

} // extern "C"

extern "C" {

// 0x299D24 png_set_gamma_fixed(png, screen_gamma, file_gamma).
// Special values: -2/-50000 and -1/-100000 (see constants). TERAMATI.
void png_set_gamma_fixed(Png* png, int32_t screen_gamma, int32_t file_gamma) {
    if (!rtran_begin(png))
        return;
    int32_t colorspace_gamma = 65909; // 0x10175
    if (screen_gamma == -2 || screen_gamma == -50000) {
        screen_gamma = 151724;
    } else if (screen_gamma == -1 || screen_gamma == -100000) {
        png->flags |= 0x5000;
        screen_gamma = 220000;
    }
    if (file_gamma == -2 || file_gamma == -50000) {
        // colorspace_gamma stays 65909
    } else if (file_gamma == -1 || file_gamma == -100000) {
        png->flags |= 0x1000;
        colorspace_gamma = 45455; // 0xb18f
    } else {
        if (file_gamma <= 0) {
            png_error(png, "invalid file gamma in png_set_gamma");
            return;
        }
        colorspace_gamma = file_gamma;
    }
    if (screen_gamma <= 0) {
        png_error(png, "invalid screen gamma in png_set_gamma");
        return;
    }
    png->colorspace.gamma = colorspace_gamma;
    png->screen_gamma = screen_gamma;
    png->colorspace.flags |= 1;
}

// 0x299E4C png_set_gamma: both doubles converted (inlined) before the
// NULL check; an out-of-range value calls png_fixed_error and then
// falls through into the invalid-screen-gamma error. TERAMATI quirk.
void png_set_gamma(Png* png, double screen_gamma, double file_gamma) {
    int32_t screen_fixed, file_fixed;
    if (!fixed_from_double(screen_gamma, &screen_fixed) ||
        !fixed_from_double(file_gamma, &file_fixed)) {
        png_fixed_error(png, "gamma value");
        png_error(png, "invalid screen gamma in png_set_gamma");
        return;
    }
    png_set_gamma_fixed(png, screen_fixed, file_fixed);
}

// 0x29A148 png_set_rgb_to_gray_fixed.
void png_set_rgb_to_gray_fixed(Png* png, int error_action,
                               int32_t red, int32_t green) {
    if (png == nullptr)
        return;
    if (png->flags & 0x40) {
        png_app_error(png, kInvalidAfter);
        return;
    }
    if (!(png->mode & 1)) {
        png_app_error(png, "invalid before the PNG header has been read");
        return;
    }
    png->flags |= 0x4000;
    if (static_cast<uint32_t>(error_action - 1) >= 3) {
        png_error(png, "invalid error action to rgb_to_gray");
        return;
    }
    png->transformations |= 0x600000u - (static_cast<uint32_t>(error_action - 1) << 21);
    if (png->color_type == 3)
        png->transformations |= 0x1000;
    if ((red | green) >= 0 && red + green < 100001) {
        png->rgb_to_gray_red_coeff =
            static_cast<uint16_t>((static_cast<uint32_t>(red) << 15) / 100000u);
        png->rgb_to_gray_green_coeff =
            static_cast<uint16_t>((static_cast<uint32_t>(green) << 15) / 100000u);
        png->rgb_to_gray_coefficients_set = 1;
        return;
    }
    if ((red | green) >= 0)
        png_app_warning(png, "ignoring out of range rgb_to_gray coefficients");
    if (png->rgb_to_gray_red_coeff == 0 && png->rgb_to_gray_green_coeff == 0) {
        // Default coefficients; coefficients_set is NOT set here. TERAMATI.
        png->rgb_to_gray_red_coeff = 0x1b38;
        png->rgb_to_gray_green_coeff = 0x5b8a;
    }
}

// 0x29A260 png_set_rgb_to_gray.
void png_set_rgb_to_gray(Png* png, int error_action, double red, double green) {
    int32_t red_fixed = png_fixed(png, red, "rgb to gray red coefficient");
    int32_t green_fixed = png_fixed(png, green, "rgb to gray green coefficient");
    png_set_rgb_to_gray_fixed(png, error_action, red_fixed, green_fixed);
}

} // extern "C"

namespace {

// png_set_quantize helpers.
void identity(uint8_t* p, int n) {
    for (int i = 0; i < n; ++i)
        p[i] = static_cast<uint8_t>(i);
}
int manhattan(const Color& a, const Color& b) {
    int d = 0;
    d += a.red > b.red ? a.red - b.red : b.red - a.red;
    d += a.green > b.green ? a.green - b.green : b.green - a.green;
    d += a.blue > b.blue ? a.blue - b.blue : b.blue - a.blue;
    return d;
}
struct QuantizeNode {
    QuantizeNode* next;
    uint8_t i, j;
};

} // namespace

extern "C" {

// 0x2994DC png_set_quantize. Three reduction paths when
// num_palette > maximum_colors: histogram sort, or iterative closest-pair
// merging with a distance threshold starting at 96 and growing by 96.
// TERAMATI, including the threshold/dist==threshold quirk (pairs at
// exactly the threshold are built but not processed that round).
void png_set_quantize(Png* png, Color* palette, int num_palette,
                      int maximum_colors, const uint16_t* histogram,
                      int full_quantize) {
    if (!rtran_begin(png))
        return;
    png->transformations |= 0x40;
    if (!full_quantize) {
        png->quantize_index = static_cast<uint8_t*>(
            png_malloc(png, static_cast<uint32_t>(num_palette)));
        identity(png->quantize_index, num_palette);
    }
    if (num_palette <= maximum_colors) {
        maximum_colors = num_palette;
        if (png->palette == nullptr)
            png->palette = palette;
    } else if (histogram != nullptr) {
        png->quantize_sort = static_cast<uint8_t*>(
            png_malloc(png, static_cast<uint32_t>(num_palette)));
        identity(png->quantize_sort, num_palette);
        // Bubble sort, descending histogram. TERAMATI.
        bool swapped = true;
        while (swapped) {
            swapped = false;
            for (int i = 0; i + 1 < num_palette; ++i) {
                uint8_t a = png->quantize_sort[i];
                uint8_t b = png->quantize_sort[i + 1];
                if (histogram[a] < histogram[b]) {
                    png->quantize_sort[i] = b;
                    png->quantize_sort[i + 1] = a;
                    swapped = true;
                }
            }
        }
        if (full_quantize) {
            if (maximum_colors >= 1) {
                int n = num_palette;
                for (int i = 0; i < maximum_colors; ++i) {
                    if (png->quantize_sort[i] >= maximum_colors) {
                        int p;
                        do {
                            p = --n;
                        } while (png->quantize_sort[p] >= maximum_colors);
                        palette[i] = palette[p];
                    }
                }
            }
        } else {
            if (maximum_colors >= 1) {
                int n = num_palette;
                for (int i = 0; i < maximum_colors; ++i) {
                    if (png->quantize_sort[i] >= maximum_colors) {
                        int p;
                        do {
                            p = --n;
                        } while (png->quantize_sort[p] >= maximum_colors);
                        Color tmp = palette[i];
                        palette[i] = palette[p];
                        palette[p] = tmp;
                        png->quantize_index[p] = static_cast<uint8_t>(i);
                        png->quantize_index[i] = static_cast<uint8_t>(p);
                        n = p;
                    }
                }
            }
            // Remap indexes beyond maximum_colors to the nearest color.
            for (int i = 0; i < num_palette; ++i) {
                if (png->quantize_index[i] >= maximum_colors) {
                    int best = 0;
                    if (maximum_colors >= 2) {
                        int best_dist = manhattan(palette[png->quantize_index[i]],
                                                  palette[0]);
                        for (int j = 1; j < maximum_colors; ++j) {
                            int d = manhattan(palette[png->quantize_index[i]],
                                              palette[j]);
                            if (d < best_dist) {
                                best_dist = d;
                                best = j;
                            }
                        }
                    }
                    png->quantize_index[i] = static_cast<uint8_t>(best);
                }
            }
        }
        png_free(png, png->quantize_sort);
        png->quantize_sort = nullptr;
        if (png->palette == nullptr)
            png->palette = palette;
    } else {
        // No histogram: merge closest palette pairs.
        png->index_to_palette = static_cast<uint8_t*>(
            png_malloc(png, static_cast<uint32_t>(num_palette)));
        png->palette_to_index = static_cast<uint8_t*>(
            png_malloc(png, static_cast<uint32_t>(num_palette)));
        identity(png->index_to_palette, num_palette);
        identity(png->palette_to_index, num_palette);
        auto** table = static_cast<QuantizeNode**>(png_calloc(png, 0x1808));
        int num = num_palette;
        int threshold = 0x60;
        while (true) {
            bool alloc_failed = false;
            for (int i = 0; i + 1 < num && !alloc_failed; ++i) {
                for (int j = i + 1; j < num; ++j) {
                    int dist = manhattan(palette[i], palette[j]);
                    if (dist > threshold)
                        continue;
                    auto* node = static_cast<QuantizeNode*>(
                        png_malloc_warn(png, 16));
                    if (node == nullptr) {
                        alloc_failed = true;
                        break;
                    }
                    node->i = static_cast<uint8_t>(i);
                    node->j = static_cast<uint8_t>(j);
                    node->next = table[dist];
                    table[dist] = node;
                }
            }
            if (!alloc_failed) {
                for (int d = 0; d < threshold && num > maximum_colors; ++d) {
                    for (QuantizeNode* node = table[d]; node != nullptr;
                         node = node->next) {
                        if (num <= maximum_colors)
                            break;
                        int i = node->i, j = node->j;
                        if (png->index_to_palette[i] >= num ||
                            png->index_to_palette[j] >= num)
                            continue;
                        // Parity picks which of the pair is removed.
                        int removed = (num & 1) ? i : j;
                        int kept = (num & 1) ? j : i;
                        --num;
                        palette[png->index_to_palette[removed]] = palette[num];
                        if (!full_quantize && num_palette >= 1) {
                            for (int k = 0; k < num_palette; ++k) {
                                if (png->quantize_index[k] ==
                                    png->index_to_palette[removed])
                                    png->quantize_index[k] =
                                        png->index_to_palette[kept];
                                if (png->quantize_index[k] == num)
                                    png->quantize_index[k] =
                                        png->index_to_palette[removed];
                            }
                        }
                        png->index_to_palette[png->palette_to_index[num]] =
                            png->index_to_palette[removed];
                        png->palette_to_index[png->index_to_palette[removed]] =
                            png->palette_to_index[num];
                        png->index_to_palette[removed] =
                            static_cast<uint8_t>(num);
                        png->palette_to_index[num] =
                            static_cast<uint8_t>(removed);
                    }
                }
            }
            for (int d = 0; d < 0x301; ++d) {
                QuantizeNode* node = table[d];
                while (node != nullptr) {
                    QuantizeNode* next = node->next;
                    png_free(png, node);
                    node = next;
                }
                table[d] = nullptr;
            }
            threshold += 0x60;
            if (num <= maximum_colors)
                break;
        }
        png_free(png, table);
        png_free(png, png->palette_to_index);
        png_free(png, png->index_to_palette);
        png->palette_to_index = nullptr;
        png->index_to_palette = nullptr;
        if (png->palette == nullptr)
            png->palette = palette;
    }
    png->num_palette = static_cast<uint16_t>(maximum_colors);
    if (!full_quantize)
        return;
    // 5-bit-per-channel lookup table. TERAMATI distance formula:
    // |dr|+|dg|+|db| + max(|dr|,|dg|,|db|) on 5-bit values.
    png->palette_lookup = static_cast<uint8_t*>(png_calloc(png, 0x8000));
    uint8_t* distance = static_cast<uint8_t*>(png_malloc(png, 0x8000));
    std::memset(distance, 0xff, 0x8000);
    for (int i = 0; i < maximum_colors; ++i) {
        int pr = palette[i].red >> 3;
        int pg = palette[i].green >> 3;
        int pb = palette[i].blue >> 3;
        for (int r = 0; r < 32; ++r) {
            int dr = r > pr ? r - pr : pr - r;
            for (int g = 0; g < 32; ++g) {
                int dg = g > pg ? g - pg : pg - g;
                for (int b = 0; b < 32; ++b) {
                    int db = b > pb ? b - pb : pb - b;
                    int m = dr > dg ? dr : dg;
                    if (db > m)
                        m = db;
                    int d = dr + dg + db + m;
                    int idx = (r << 10) | (g << 5) | b;
                    if (d < distance[idx]) {
                        distance[idx] = static_cast<uint8_t>(d);
                        png->palette_lookup[idx] = static_cast<uint8_t>(i);
                    }
                }
            }
        }
    }
    png_free(png, distance);
}

} // extern "C"

extern "C" {

// 0x29AE1C png_read_transform_info. Channels: palette 1, color 3,
// gray 1, +1 for alpha unless stripped. The previous formula
// ((ct & 2) | 1) then +1 unless palette double-counted alpha
// (RGBA reported 5 channels, info_rowbytes 80 vs transformed 64
// at width 16), so every png_read_update_info errored with
// "internal row size calculation error" on device while
// png_start_read_image passed (TERAMATI A/B wave15png triage;
// the +1 was the alpha adjustment misread as unconditional).
void png_read_transform_info(Png* png, Info* info) {
    uint32_t trans = png->transformations;
    if (trans & 0x1000) {
        if (info->color_type == 3) {
            info->color_type = png->num_trans ? 6 : 2;
            info->bit_depth = 8;
            info->num_trans = 0;
            if (png->palette == nullptr) {
                png_error(png, "Palette is NULL in indexed image");
                return;
            }
        } else {
            if ((trans & 0x2000000) && png->num_trans != 0)
                info->color_type |= 4;
            if (info->bit_depth <= 7)
                info->bit_depth = 8;
            info->num_trans = 0;
        }
    }
    if (trans & 0x80)
        info->background = png->background;
    uint32_t bit_depth = info->bit_depth;
    info->colorspace.gamma = png->colorspace.gamma;
    if (bit_depth == 16 && (trans & 0x4000000 || trans & 0x400)) {
        bit_depth = 8;
        info->bit_depth = 8;
    }
    if (trans & 0x4000)
        info->color_type |= 2;
    if (trans & 0x600000)
        info->color_type &= static_cast<uint8_t>(~2);
    if (trans & 0x40) {
        // Only the test uses ct|4; it is not stored. TERAMATI quirk.
        if ((info->color_type | 4) == 6 && png->palette_lookup != nullptr &&
            bit_depth == 8)
            info->color_type = 3;
    }
    if (trans & 0x200) {
        if (bit_depth == 8 && info->color_type != 3) {
            bit_depth = 16;
            info->bit_depth = 16;
        }
    }
    if ((trans & 0x4) && bit_depth <= 7) {
        bit_depth = 8;
        info->bit_depth = 8;
    }
    uint32_t ct = info->color_type;
    uint32_t channels = ct == 3 ? 1 : ((ct & 2) ? 3 : 1);
    info->channels = static_cast<uint8_t>(channels);
    if (trans & 0x40000) {
        ct &= ~4u;
        info->color_type = static_cast<uint8_t>(ct);
        info->num_trans = 0;
    } else if (ct & 4) {
        channels += 1;
        info->channels = static_cast<uint8_t>(channels);
    }
    if (trans & 0x8000) {
        if ((ct | 2) == 2) {
            channels += 1;
            info->channels = static_cast<uint8_t>(channels);
            if (trans & 0x1000000) {
                ct |= 4;
                info->color_type = static_cast<uint8_t>(ct);
            }
        }
    }
    if (trans & 0x100000) {
        if (png->user_transform_depth != 0) {
            bit_depth = png->user_transform_depth;
            info->bit_depth = static_cast<uint8_t>(bit_depth);
        }
        if (png->user_transform_channels != 0) {
            channels = png->user_transform_channels;
            info->channels = static_cast<uint8_t>(channels);
        }
    }
    uint32_t pixel_depth = bit_depth * (channels & 0xff);
    info->pixel_depth = static_cast<uint8_t>(pixel_depth);
    std::size_t rowbytes = rowbytes_for(pixel_depth, 0xff, info->width);
    info->rowbytes = rowbytes;
    png->info_rowbytes = rowbytes;
}

} // extern "C"

namespace {

// Composite helpers for png_init_read_transformations palette handling.
uint8_t composite8(uint8_t fg, uint8_t alpha, uint32_t bg) {
    return static_cast<uint8_t>(
        div255(static_cast<uint32_t>(fg) * alpha +
               static_cast<uint32_t>(alpha ^ 0xff) * bg));
}

} // namespace

extern "C" {

// 0x29A2DC png_init_read_transformations.
void png_init_read_transformations(Png* png) {
    int32_t file_gamma = png->colorspace.gamma;
    int32_t screen_gamma = png->screen_gamma;
    int significant;
    if (file_gamma != 0 && screen_gamma != 0) {
        int32_t result;
        if (png_muldiv(&result, file_gamma, screen_gamma, 100000) == 0)
            significant = 1;
        else
            significant = png_gamma_significant(result) != 0;
    } else if (file_gamma == 0 && screen_gamma != 0) {
        png->colorspace.gamma = png_reciprocal(screen_gamma);
        significant = 0;
    } else if (file_gamma != 0 && screen_gamma == 0) {
        png->screen_gamma = png_reciprocal(file_gamma);
        significant = 0;
    } else {
        png->colorspace.gamma = 100000;
        png->screen_gamma = 100000;
        significant = 0;
    }
    png->colorspace.flags |= 1;
    if (significant)
        png->transformations |= 0x2000;
    else
        png->transformations &= ~0x2000u;
    if ((png->transformations & 0x40080) == 0x40000) {
        png->transformations &= 0xfd7ffeffu;
        png->flags &= ~0x2000u;
        png->num_trans = 0;
    }
    if (!png_gamma_significant(png->screen_gamma)) {
        png->transformations &= ~0x800000u;
        png->flags &= ~0x2000u;
    }
    if (png->transformations & 0x600000)
        png_colorspace_set_rgb_coefficients(png);
    uint32_t trans = png->transformations;
    if (trans & 0x100) {
        if (!(png->color_type & 2))
            png->mode |= 0x800;
    } else if ((0x4080 & ~trans) == 0) {
        if (png->background.red == png->background.green &&
            png->background.red == png->background.blue) {
            png->background.gray = png->background.red;
            png->mode |= 0x800;
        }
    }
    // tRNS / alpha handling.
    if (png->color_type == 3) {
        int have_zero = 0;
        bool partial = false;
        for (int i = 0; i < png->num_trans; ++i) {
            uint8_t alpha = png->trans_alpha[i];
            if (alpha == 0xff)
                continue;
            if (alpha != 0) {
                partial = true;
                break;
            }
            have_zero = 1;
        }
        if (!partial) {
            png->transformations &= ~0x800000u;
            png->flags &= ~0x2000u;
            if (!have_zero)
                png->transformations &= 0xff7ffe7fu;
        }
        trans = png->transformations;
        if ((0x1100 & ~trans) == 0) {
            const Color& bg = png->palette[png->background.index & 0xff];
            png->background.red = bg.red;
            png->background.green = bg.green;
            png->background.blue = bg.blue;
            if (png->num_trans != 0 &&
                (trans & 0x2080000) == 0x80000) {
                for (int i = 0; i < png->num_trans; ++i)
                    png->trans_alpha[i] =
                        static_cast<uint8_t>(~png->trans_alpha[i]);
            }
        }
    } else {
        if (!(png->color_type & 4)) {
            png->transformations &= ~0x800000u;
            png->flags &= ~0x2000u;
            if (png->num_trans == 0)
                png->transformations &= 0xff7ffe7fu;
        }
        trans = png->transformations;
        if (!(png->color_type & 2) && (trans & 0x1100) == 0x1100) {
                uint32_t bg_gray = png->background.gray;
                uint32_t trans_gray = png->trans_color.gray;
                switch (png->bit_depth) {
                case 4:
                    bg_gray += bg_gray << 4;
                    trans_gray += trans_gray << 4;
                    break;
                case 2:
                    bg_gray *= 0x55;
                    trans_gray *= 0x55;
                    break;
                case 1:
                    bg_gray = (bg_gray << 8) - bg_gray;
                    trans_gray = (trans_gray << 8) - trans_gray;
                    break;
                default:
                    break;
                }
                png->background.red = static_cast<uint16_t>(bg_gray);
                png->background.green = static_cast<uint16_t>(bg_gray);
                png->background.blue = static_cast<uint16_t>(bg_gray);
                if (!(trans & 0x2000000)) {
                    png->trans_color.red = static_cast<uint16_t>(trans_gray);
                    png->trans_color.green = static_cast<uint16_t>(trans_gray);
                    png->trans_color.blue = static_cast<uint16_t>(trans_gray);
                }
        }
    }
    trans = png->transformations;
    // Background 8 <-> 16 bit scaling. TERAMATI formulas.
    if ((trans & 0x380) == 0x280 && png->bit_depth != 16) {
        uint16_t* fields[4] = {&png->background.red, &png->background.green,
                               &png->background.blue, &png->background.gray};
        for (uint16_t* f : fields)
            *f = static_cast<uint16_t>(((*f << 8) - *f + 0x807f) >> 16);
    }
    if ((trans & 0x180) == 0x80 && (trans & 0x4000400) != 0 &&
        png->bit_depth == 16) {
        uint16_t* fields[4] = {&png->background.red, &png->background.green,
                               &png->background.blue, &png->background.gray};
        for (uint16_t* f : fields)
            *f = static_cast<uint16_t>(*f + (*f << 8));
    }
    png->background_1 = png->background;

    // Decide whether a gamma table is needed.
    bool build_gamma = false;
    if (trans & 0x2000) {
        build_gamma = true;
    } else {
        if (trans & 0x600000) {
            if (png_gamma_significant(png->colorspace.gamma) ||
                png_gamma_significant(png->screen_gamma))
                build_gamma = true;
            trans = png->transformations;
        }
        if (!build_gamma && (trans & 0x80)) {
            if (png_gamma_significant(png->colorspace.gamma) ||
                png_gamma_significant(png->screen_gamma)) {
                build_gamma = true;
            } else if (png->background_gamma_type == 3 &&
                       png_gamma_significant(png->background_gamma)) {
                build_gamma = true;
            }
        }
    }
    if (!build_gamma) {
        trans = png->transformations;
        if (trans & 0x800000) {
            if (png_gamma_significant(png->screen_gamma))
                build_gamma = true;
            trans = png->transformations;
        }
        if (!build_gamma && (trans & 0x80) && png->color_type == 3 &&
            png->num_trans == 0) {
            png->transformations &= ~0x80u;
        } else if (!build_gamma && (trans & 0x80) && png->color_type == 3 &&
                   png->num_trans != 0) {
            // Composite palette on background, no gamma.
            for (int i = 0; i < png->num_trans; ++i) {
                uint8_t alpha = png->trans_alpha[i];
                if (alpha == 0xff)
                    continue;
                if (alpha == 0) {
                    png->palette[i].red =
                        static_cast<uint8_t>(png->background.red);
                    png->palette[i].green =
                        static_cast<uint8_t>(png->background.green);
                    png->palette[i].blue =
                        static_cast<uint8_t>(png->background.blue);
                } else {
                    png->palette[i].red = composite8(
                        png->palette[i].red, alpha, png->background.red & 0xff);
                    png->palette[i].green = composite8(
                        png->palette[i].green, alpha,
                        png->background.green & 0xff);
                    png->palette[i].blue = composite8(
                        png->palette[i].blue, alpha,
                        png->background.blue & 0xff);
                }
            }
            png->transformations &= ~0x80u;
        }
    }
    if (build_gamma) {
        png_build_gamma_table(png, png->bit_depth);
        trans = png->transformations;
        if (!(trans & 0x80)) {
            if (png->color_type == 3 &&
                !((trans & 0x1000) && (trans & 0x600000))) {
                for (int i = 0; i < png->num_palette; ++i) {
                    png->palette[i].red = png->gamma_table[png->palette[i].red];
                    png->palette[i].green =
                        png->gamma_table[png->palette[i].green];
                    png->palette[i].blue =
                        png->gamma_table[png->palette[i].blue];
                }
                png->transformations &= ~0x2000u;
            }
        } else {
            if (trans & 0x600000)
                png_warning(png,
                            "libpng does not support gamma+background+rgb_to_gray");
            if (png->color_type == 3) {
                // Palette background + gamma.
                int32_t gamma_to_1_value = 100000;
                int32_t gamma_from_1_value = 100000;
                uint32_t bg_r, bg_g, bg_b;   // gamma-corrected background
                uint32_t bg1_r, bg1_g, bg1_b; // linear background
                if (png->background_gamma_type == 2) {
                    bg_r = png->gamma_table[png->background.red];
                    bg_g = png->gamma_table[png->background.green];
                    bg_b = png->gamma_table[png->background.blue];
                    bg1_r = png->gamma_to_1[png->background.red];
                    bg1_g = png->gamma_to_1[png->background.green];
                    bg1_b = png->gamma_to_1[png->background.blue];
                } else {
                    if (png->background_gamma_type == 1) {
                        gamma_from_1_value = png->screen_gamma;
                    } else if (png->background_gamma_type == 3) {
                        gamma_from_1_value =
                            png_reciprocal(png->background_gamma);
                        gamma_to_1_value = png_reciprocal2(
                            png->background_gamma, png->screen_gamma);
                    }
                    if (png_gamma_significant(gamma_to_1_value)) {
                        bg_r = png_gamma_8bit_correct(png->background.red,
                                                      gamma_to_1_value);
                        bg_g = png_gamma_8bit_correct(png->background.green,
                                                      gamma_to_1_value);
                        bg_b = png_gamma_8bit_correct(png->background.blue,
                                                      gamma_to_1_value);
                    } else {
                        bg_r = png->background.red;
                        bg_g = static_cast<uint8_t>(png->background.green);
                        bg_b = static_cast<uint8_t>(png->background.blue);
                    }
                    if (png_gamma_significant(gamma_from_1_value)) {
                        bg1_r = png_gamma_8bit_correct(png->background.red,
                                                       gamma_from_1_value);
                        bg1_g = png_gamma_8bit_correct(png->background.green,
                                                       gamma_from_1_value);
                        bg1_b = png_gamma_8bit_correct(png->background.blue,
                                                       gamma_from_1_value);
                    } else {
                        bg1_r = png->background.red;
                        bg1_g = static_cast<uint8_t>(png->background.green);
                        bg1_b = static_cast<uint8_t>(png->background.blue);
                    }
                }
                bg1_r &= 0xff;
                bg1_g &= 0xff;
                bg1_b &= 0xff;
                for (int i = 0; i < png->num_palette; ++i) {
                    if (i < png->num_trans) {
                        uint8_t alpha = png->trans_alpha[i];
                        if (alpha == 0) {
                            png->palette[i].red = static_cast<uint8_t>(bg_r);
                            png->palette[i].green = static_cast<uint8_t>(bg_g);
                            png->palette[i].blue = static_cast<uint8_t>(bg_b);
                            continue;
                        }
                        if (alpha != 0xff) {
                            uint8_t* ch[3] = {&png->palette[i].red,
                                              &png->palette[i].green,
                                              &png->palette[i].blue};
                            uint32_t bg1[3] = {bg1_r, bg1_g, bg1_b};
                            for (int c = 0; c < 3; ++c) {
                                uint32_t t = div255(
                                    static_cast<uint32_t>(
                                        png->gamma_to_1[*ch[c]]) * alpha +
                                    static_cast<uint32_t>(alpha ^ 0xff) * bg1[c]);
                                *ch[c] = png->gamma_from_1[t & 0xff];
                            }
                            continue;
                        }
                    }
                    png->palette[i].red = png->gamma_table[png->palette[i].red];
                    png->palette[i].green =
                        png->gamma_table[png->palette[i].green];
                    png->palette[i].blue =
                        png->gamma_table[png->palette[i].blue];
                }
                png->transformations &= ~0x2081u;
            } else {
                // Non-palette background gamma correction.
                int32_t gamma_from_1_value;
                int32_t gamma_to_1_value = 100000;
                switch (png->background_gamma_type) {
                case 3:
                    gamma_from_1_value = png_reciprocal(png->background_gamma);
                    gamma_to_1_value = png_reciprocal2(png->background_gamma,
                                                       png->screen_gamma);
                    break;
                case 2:
                    gamma_from_1_value = png_reciprocal(png->colorspace.gamma);
                    gamma_to_1_value = png_reciprocal2(png->colorspace.gamma,
                                                       png->screen_gamma);
                    break;
                case 1:
                    gamma_from_1_value = png->screen_gamma;
                    break;
                default:
                    png_error(png, "invalid background gamma type");
                    return;
                }
                int sig_from = png_gamma_significant(gamma_from_1_value);
                int sig_to = png_gamma_significant(gamma_to_1_value);
                if (sig_from)
                    png->background_1.gray = static_cast<uint16_t>(
                        png_gamma_correct(png, png->background.gray,
                                          gamma_from_1_value));
                if (sig_to)
                    png->background.gray = static_cast<uint16_t>(
                        png_gamma_correct(png, png->background.gray,
                                          gamma_to_1_value));
                if (png->background.red == png->background.green &&
                    png->background.red == png->background.blue &&
                    png->background.red == png->background.gray) {
                    png->background.blue = png->background.red;
                    png->background.green = png->background.red;
                    png->background_1.blue = png->background_1.gray;
                    png->background_1.green = png->background_1.gray;
                    png->background_1.red = png->background_1.gray;
                } else {
                    if (sig_from) {
                        png->background_1.red = static_cast<uint16_t>(
                            png_gamma_correct(png, png->background.red,
                                              gamma_from_1_value));
                        png->background_1.green = static_cast<uint16_t>(
                            png_gamma_correct(png, png->background.green,
                                              gamma_from_1_value));
                        png->background_1.blue = static_cast<uint16_t>(
                            png_gamma_correct(png, png->background.blue,
                                              gamma_from_1_value));
                    }
                    if (sig_to) {
                        png->background.red = static_cast<uint16_t>(
                            png_gamma_correct(png, png->background.red,
                                              gamma_to_1_value));
                        png->background.green = static_cast<uint16_t>(
                            png_gamma_correct(png, png->background.green,
                                              gamma_to_1_value));
                        png->background.blue = static_cast<uint16_t>(
                            png_gamma_correct(png, png->background.blue,
                                              gamma_to_1_value));
                    }
                }
                png->background_gamma_type = 1;
            }
        }
    }
    // Significant-bit shift of the palette. TERAMATI.
    trans = png->transformations;
    if ((trans & 0x1008) == 8 && png->color_type == 3) {
        png->transformations &= ~8u;
        uint8_t sig[3] = {png->sig_bit.red, png->sig_bit.green,
                          png->sig_bit.blue};
        for (int c = 0; c < 3; ++c) {
            if (sig[c] == 0)
                continue;
            int shift = 8 - sig[c];
            if (shift < 1)
                continue;
            for (int i = 0; i < png->num_palette; ++i) {
                uint8_t* ch[3] = {&png->palette[i].red, &png->palette[i].green,
                                  &png->palette[i].blue};
                *ch[c] = static_cast<uint8_t>(*ch[c] >> shift);
            }
        }
    }
}

} // extern "C"

extern "C" {

// pngtrans.c setters: NULL no-op, no app-error check (except filler /
// add_alpha / user_transform_info). TERAMATI bits.
void png_set_bgr(Png* png) { // 0x2A4E60
    if (png != nullptr)
        png->transformations |= 0x1;
}
void png_set_swap(Png* png) { // 0x2A4E74, only for 16-bit
    if (png != nullptr && png->bit_depth == 16)
        png->transformations |= 0x10;
}
void png_set_packing(Png* png) { // 0x2A4E94, only bit_depth <= 7
    if (png != nullptr && png->bit_depth <= 7) {
        png->usr_bit_depth = 8;
        png->transformations |= 0x4;
    }
}
void png_set_packswap(Png* png) { // 0x2A4EBC
    if (png != nullptr && png->bit_depth <= 7)
        png->transformations |= 0x10000;
}
void png_set_shift(Png* png, const Color8* sig_bit) { // 0x2A4EDC
    if (png != nullptr) {
        png->transformations |= 0x8;
        png->shift = *sig_bit;
    }
}
// 0x2A4F04 png_set_interlace_handling: 7 passes if interlaced else 1;
// NULL returns 1. TERAMATI.
int png_set_interlace_handling(Png* png) {
    if (png == nullptr)
        return 1;
    if (png->interlaced == 0)
        return 1;
    png->transformations |= 0x2;
    return 7;
}

namespace {
// Shared png_set_filler/png_set_add_alpha body. Returns false on the
// app-error path (filler tail-calls it; add_alpha falls through to its
// extra bit check). TERAMATI.
static bool set_filler_common(Png* png, uint32_t filler, int flags) {
    if (png->mode & 0x8000) {
        png->filler = static_cast<uint16_t>(filler);
    } else if (png->color_type == 2) {
        png->usr_channels = 4;
    } else if (png->color_type == 0) {
        if (png->bit_depth <= 7) {
            png_app_error(
                png, "png_set_filler is invalid for low bit depth gray output");
            return false;
        }
        png->usr_channels = 2;
    } else {
        png_app_error(png, "png_set_filler: inappropriate color type");
        return false;
    }
    png->transformations |= 0x8000;
    if (flags == 1)
        png->flags |= 0x80;
    else
        png->flags &= ~0x80u;
    return true;
}
} // namespace

void png_set_filler(Png* png, uint32_t filler, int flags) { // 0x2A4F34
    if (png != nullptr)
        set_filler_common(png, filler, flags);
}
// 0x2A4FB8 png_set_add_alpha: filler plus bit 0x1000000 whenever the
// 0x8000 bit is set afterwards (including after an app error return).
void png_set_add_alpha(Png* png, uint32_t filler, int flags) {
    if (png == nullptr)
        return;
    set_filler_common(png, filler, flags);
    if (png->transformations & 0x8000)
        png->transformations |= 0x1000000;
}
void png_set_swap_alpha(Png* png) { // 0x2A5074
    if (png != nullptr)
        png->transformations |= 0x20000;
}
void png_set_invert_alpha(Png* png) { // 0x2A5088
    if (png != nullptr)
        png->transformations |= 0x80000;
}
void png_set_invert_mono(Png* png) { // 0x2A509C
    if (png != nullptr)
        png->transformations |= 0x20;
}

// 0x2A58CC png_set_user_transform_info.
void png_set_user_transform_info(Png* png, void* ptr, int depth, int channels) {
    if (png == nullptr)
        return;
    if ((png->mode & 0x8000) && (png->flags & 0x40)) {
        png_app_error(
            png, "info change after png_start_read_image or png_read_update_info");
        return;
    }
    png->user_transform_ptr = ptr;
    png->user_transform_depth = static_cast<uint8_t>(depth);
    png->user_transform_channels = static_cast<uint8_t>(channels);
}
// 0x2A58FC / 0x2A5908 / 0x2A591C getters; NULL defaults  NULL/-1/8.
void* png_get_user_transform_ptr(Png* png) {
    return png != nullptr ? png->user_transform_ptr : nullptr;
}
int32_t png_get_current_row_number(Png* png) {
    return png != nullptr ? static_cast<int32_t>(png->row_number) : -1;
}
int32_t png_get_current_pass_number(Png* png) {
    return png != nullptr ? png->pass : 8;
}

// 0x2A50B0 png_do_invert: gray (ct 0) inverts the whole row;
// gray+alpha (ct 4) inverts only the gray sample. TERAMATI.
void png_do_invert(RowInfo* row_info, uint8_t* row) {
    if (row_info->color_type == 4) {
        if (row_info->bit_depth == 16) {
            for (std::size_t i = 0; i < row_info->rowbytes; i += 4) {
                row[i] = static_cast<uint8_t>(~row[i]);
                row[i + 1] = static_cast<uint8_t>(~row[i + 1]);
            }
        } else if (row_info->bit_depth == 8) {
            for (std::size_t i = 0; i < row_info->rowbytes; i += 2)
                row[i] = static_cast<uint8_t>(~row[i]);
        }
    } else if (row_info->color_type == 0) {
        for (std::size_t i = 0; i < row_info->rowbytes; ++i)
            row[i] = static_cast<uint8_t>(~row[i]);
    }
}

// 0x2A51A8 png_do_swap: byte-swap 16-bit samples, width*channels.
void png_do_swap(RowInfo* row_info, uint8_t* row) {
    if (row_info->bit_depth != 16)
        return;
    uint32_t n = row_info->width * row_info->channels;
    for (uint32_t i = 0; i < n; ++i) {
        uint8_t tmp = row[2 * i];
        row[2 * i] = row[2 * i + 1];
        row[2 * i + 1] = tmp;
    }
}

// 0x2A524C png_do_packswap: reverse sample order within each byte via
// the 1/2/4-bit tables at 0x717a5c/0x717b5c/0x717c5c (verified equal
// to group reversal). TERAMATI.
void png_do_packswap(RowInfo* row_info, uint8_t* row) {
    int bits = row_info->bit_depth;
    if (bits != 1 && bits != 2 && bits != 4)
        return;
    int groups = 8 / bits;
    uint32_t mask = (1u << bits) - 1;
    for (std::size_t i = 0; i < row_info->rowbytes; ++i) {
        uint32_t v = row[i], r = 0;
        for (int g = 0; g < groups; ++g)
            r |= ((v >> (g * bits)) & mask) << ((groups - 1 - g) * bits);
        row[i] = static_cast<uint8_t>(r);
    }
}

// 0x2A52C8 png_do_strip_channel(row_info, row, at_start).
// at_start != 0 strips the first channel, else the last. Rowbytes is
// recomputed with the compiled pointer formula, so odd rowbytes keep
// the original rounding. TERAMATI.
void png_do_strip_channel(RowInfo* row_info, uint8_t* row, int at_start) {
    int channels = row_info->channels;
    int bit_depth = row_info->bit_depth;
    if ((channels != 2 && channels != 4) ||
        (bit_depth != 8 && bit_depth != 16))
        return;
    int sample_bytes = bit_depth / 8;
    int stride = channels * sample_bytes;
    int keep = (channels - 1) * sample_bytes;
    // TERAMATI disasm (CSINC semantics): strip-last starts at the
    // second pixel for both bit depths (src=row+stride, dst=row+keep);
    // no +1 quirk on the 8-bit path.
    std::size_t src_off, dst_off;
    if (at_start) {
        src_off = sample_bytes;
        dst_off = 0;
    } else {
        src_off = stride;
        dst_off = keep;
    }
    uint8_t* end = row + row_info->rowbytes;
    uint8_t* src = row + src_off;
    uint8_t* dst = row + dst_off;
    std::size_t new_rowbytes = dst_off;
    if (src < end) {
        // Compiled dst-end formula. TERAMATI.
        std::size_t count = (row_info->rowbytes - 1 - src_off) /
                            static_cast<std::size_t>(stride);
        new_rowbytes = dst_off + count * keep + keep;
        uint8_t* d = dst;
        for (uint8_t* s = src; s < end; s += stride, d += keep)
            std::memcpy(d, s, keep);
    }
    row_info->pixel_depth = static_cast<uint8_t>(keep * 8);
    row_info->channels = static_cast<uint8_t>(channels - 1);
    if (channels == 4 && row_info->color_type == 6)
        row_info->color_type = 2;
    if (channels == 2 && row_info->color_type == 4)
        row_info->color_type = 0;
    row_info->rowbytes = new_rowbytes;
}

// 0x2A54F8 png_do_bgr: swap red/blue for ct 2/6 at 8/16 bits.
void png_do_bgr(RowInfo* row_info, uint8_t* row) {
    if (!(row_info->color_type & 2))
        return;
    if (row_info->color_type != 2 && row_info->color_type != 6)
        return;
    int sample_bytes;
    if (row_info->bit_depth == 8)
        sample_bytes = 1;
    else if (row_info->bit_depth == 16)
        sample_bytes = 2;
    else
        return;
    int channels = row_info->color_type == 6 ? 4 : 3;
    int stride = channels * sample_bytes;
    for (uint32_t i = 0; i < row_info->width; ++i) {
        uint8_t* p = row + i * stride;
        for (int b = 0; b < sample_bytes; ++b) {
            uint8_t tmp = p[b];
            p[b] = p[2 * sample_bytes + b];
            p[2 * sample_bytes + b] = tmp;
        }
    }
}

// 0x2A56CC png_do_check_palette_indexes: track the maximum palette
// index in png->row_buf (byte 0 is the filter byte and is skipped).
// TERAMATI.
void png_do_check_palette_indexes(Png* png, RowInfo* row_info) {
    if (png->num_palette == 0)
        return;
    int bit_depth = row_info->bit_depth;
    if ((1 << bit_depth) <= png->num_palette)
        return;
    if (bit_depth != 1 && bit_depth != 2 && bit_depth != 4 && bit_depth != 8)
        return;
    uint8_t* row = png->row_buf;
    std::size_t rowbytes = row_info->rowbytes;
    if (rowbytes == 0)
        return;
    int shift = static_cast<int>(
        (0u - row_info->pixel_depth * row_info->width) & 7);
    auto update = [&](int value) {
        if (value > png->num_palette_max)
            png->num_palette_max = value;
    };
    // Last byte first (padding bits shifted out), then the rest.
    uint8_t last = row[rowbytes];
    if (bit_depth == 1) {
        if ((last >> shift) != 0)
            png->num_palette_max = 1;
        for (std::size_t i = rowbytes - 1; i >= 1; --i)
            if (row[i] != 0)
                png->num_palette_max = 1;
    } else if (bit_depth == 8) {
        for (std::size_t i = rowbytes; i >= 1; --i)
            update(row[i]);
    } else if (bit_depth == 4) {
        int v = last >> shift;
        update(v & 0xf);
        update(v >> 4);
        for (std::size_t i = rowbytes - 1; i >= 1; --i) {
            update(row[i] & 0xf);
            update(row[i] >> 4);
        }
    } else { // 2
        int v = last >> shift;
        update(v & 0x3);
        update((v >> 2) & 0x3);
        update((v >> 4) & 0x3);
        update(v >> 6);
        for (std::size_t i = rowbytes - 1; i >= 1; --i) {
            update(row[i] & 0x3);
            update((row[i] >> 2) & 0x3);
            update((row[i] >> 4) & 0x3);
            update(row[i] >> 6);
        }
    }
}

} // extern "C"

extern "C" {

// 0x29D7E4 png_do_expand(row_info, row, trans_color).
// Gray -> gray+alpha, RGB -> RGBA, alpha 0 where the pixel equals the
// transparent color. Low-bit-depth gray is first expanded to 8 bits
// (replicating the sample). TERAMATI, including info updates for
// unsupported bit depths.
void png_do_expand(RowInfo* row_info, uint8_t* row, const Color16* trans) {
    uint32_t width = row_info->width;
    if (row_info->color_type == 0) {
        uint32_t trans_gray = trans != nullptr ? trans->gray : 0;
        if (row_info->bit_depth <= 7) {
            int bit_depth = row_info->bit_depth;
            if (bit_depth == 1 || bit_depth == 2 || bit_depth == 4) {
                uint32_t expanded_trans;
                if (bit_depth == 1)
                    expanded_trans = (trans_gray & 1) ? 0xff : 0;
                else if (bit_depth == 2)
                    expanded_trans = (trans_gray & 3) * 0x55;
                else
                    expanded_trans = (trans_gray & 0xf) |
                                     ((trans_gray & 0xf) << 4);
                // Unpack backwards, replicating each sample to 8 bits.
                for (uint32_t i = width; i-- > 0;) {
                    uint32_t bit_pos = i * bit_depth;
                    uint32_t shift = 8 - bit_depth - (bit_pos & 7);
                    uint32_t v = (row[bit_pos >> 3] >> shift) &
                                 ((1u << bit_depth) - 1);
                    if (bit_depth == 1)
                        v = v ? 0xff : 0;
                    else if (bit_depth == 2)
                        v *= 0x55;
                    else
                        v |= v << 4;
                    row[i] = static_cast<uint8_t>(v);
                }
                trans_gray = expanded_trans;
            }
            row_info->bit_depth = 8;
            row_info->pixel_depth = 8;
            row_info->rowbytes = width;
            if (trans == nullptr)
                return;
            // Fall through to 8-bit gray+alpha expansion below.
        } else if (trans == nullptr) {
            return;
        }
        if (row_info->bit_depth == 8) {
            for (uint32_t i = width; i-- > 0;) {
                uint8_t v = row[i];
                row[2 * i] = v;
                row[2 * i + 1] =
                    (v == (trans_gray & 0xff)) ? 0 : 0xff;
            }
        } else if (row_info->bit_depth == 16) {
            for (uint32_t i = width; i-- > 0;) {
                uint16_t v = get16(row + 2 * i);
                put16(row + 4 * i, v);
                uint8_t alpha = (v == trans_gray) ? 0 : 0xff;
                row[4 * i + 2] = alpha;
                row[4 * i + 3] = alpha;
            }
        } else {
            return;
        }
        uint32_t pixel_depth = row_info->bit_depth * 2;
        row_info->color_type = 4;
        row_info->channels = 2;
        row_info->pixel_depth = static_cast<uint8_t>(pixel_depth);
        row_info->rowbytes = rowbytes_for(pixel_depth, 0xfe, width);
        return;
    }
    if (trans == nullptr || row_info->color_type != 2)
        return;
    if (row_info->bit_depth == 8) {
        for (uint32_t i = width; i-- > 0;) {
            uint8_t r = row[3 * i], g = row[3 * i + 1], b = row[3 * i + 2];
            row[4 * i] = r;
            row[4 * i + 1] = g;
            row[4 * i + 2] = b;
            row[4 * i + 3] = (r == (trans->red & 0xff) &&
                              g == (trans->green & 0xff) &&
                              b == (trans->blue & 0xff))
                                 ? 0
                                 : 0xff;
        }
    } else if (row_info->bit_depth == 16) {
        for (uint32_t i = width; i-- > 0;) {
            uint16_t r = get16(row + 6 * i), g = get16(row + 6 * i + 2),
                     b = get16(row + 6 * i + 4);
            put16(row + 8 * i, r);
            put16(row + 8 * i + 2, g);
            put16(row + 8 * i + 4, b);
            uint8_t alpha = (r == trans->red && g == trans->green &&
                             b == trans->blue)
                                ? 0
                                : 0xff;
            row[8 * i + 6] = alpha;
            row[8 * i + 7] = alpha;
        }
    }
    uint32_t pixel_depth = row_info->bit_depth * 4;
    row_info->color_type = 6;
    row_info->channels = 4;
    row_info->pixel_depth = static_cast<uint8_t>(pixel_depth);
    row_info->rowbytes = rowbytes_for(pixel_depth, 0xfc, width);
}

// 0x29DC0C png_do_gray_to_rgb: in-place backwards expansion.
// bit_depth < 8 or color bit set: no-op. Other color types only get
// the info update. TERAMATI.
void png_do_gray_to_rgb(RowInfo* row_info, uint8_t* row) {
    if (row_info->bit_depth < 8 || (row_info->color_type & 2))
        return;
    uint32_t width = row_info->width;
    int sample_bytes = row_info->bit_depth == 8 ? 1 : 2;
    if (row_info->color_type == 0) {
        for (uint32_t i = width; i-- > 0;) {
            for (int c = 0; c < 3; ++c)
                std::memcpy(row + (3 * i + c) * sample_bytes,
                            row + i * sample_bytes, sample_bytes);
        }
    } else if (row_info->color_type == 4) {
        for (uint32_t i = width; i-- > 0;) {
            uint8_t alpha[2];
            std::memcpy(alpha, row + (2 * i + 1) * sample_bytes, sample_bytes);
            for (int c = 0; c < 3; ++c)
                std::memcpy(row + (4 * i + c) * sample_bytes,
                            row + 2 * i * sample_bytes, sample_bytes);
            std::memcpy(row + (4 * i + 3) * sample_bytes, alpha, sample_bytes);
        }
    }
    uint32_t channels = static_cast<uint8_t>(row_info->channels + 2);
    row_info->channels = static_cast<uint8_t>(channels);
    row_info->color_type |= 2;
    uint32_t pixel_depth = row_info->bit_depth * channels;
    row_info->pixel_depth = static_cast<uint8_t>(pixel_depth);
    row_info->rowbytes = rowbytes_for(pixel_depth, 0xff, width);
}

} // extern "C"

namespace {

// ---- png_do_read_transformations helpers (all inlined in target) ----

// Palette expand (0x29b090): unpack indexes, then RGB/RGBA.
void expand_palette(Png* png, RowInfo* info, uint8_t* row) {
    uint32_t width = info->width;
    int bit_depth = info->bit_depth;
    if (bit_depth <= 7) {
        if (bit_depth == 1 || bit_depth == 2 || bit_depth == 4) {
            for (uint32_t i = width; i-- > 0;) {
                uint32_t bit_pos = i * bit_depth;
                uint32_t shift = 8 - bit_depth - (bit_pos & 7);
                row[1 + i] = static_cast<uint8_t>(
                    (row[1 + (bit_pos >> 3)] >> shift) &
                    ((1u << bit_depth) - 1));
            }
        }
        info->bit_depth = 8;
        info->pixel_depth = 8;
        info->rowbytes = width;
    } else if (bit_depth != 8) {
        return;
    }
    if (png->num_trans != 0) {
        for (uint32_t i = width; i-- > 0;) {
            uint8_t idx = row[1 + i];
            uint8_t* dst = row + 1 + 4 * i;
            dst[3] = idx < png->num_trans ? png->trans_alpha[idx] : 0xff;
            dst[2] = png->palette[idx].blue;
            dst[1] = png->palette[idx].green;
            dst[0] = png->palette[idx].red;
        }
        info->bit_depth = 8;
        info->pixel_depth = 32;
        info->color_type = 6;
        info->channels = 4;
        info->rowbytes = static_cast<std::size_t>(width) * 4;
    } else {
        for (uint32_t i = width; i-- > 0;) {
            uint8_t idx = row[1 + i];
            uint8_t* dst = row + 1 + 3 * i;
            dst[2] = png->palette[idx].blue;
            dst[1] = png->palette[idx].green;
            dst[0] = png->palette[idx].red;
        }
        info->bit_depth = 8;
        info->pixel_depth = 24;
        info->color_type = 2;
        info->channels = 3;
        info->rowbytes = static_cast<std::size_t>(width) * 3;
    }
}

// RGB to gray (0x29b354). Returns true if a non-gray pixel was found.
// Caller handles status/warning/error and the info update is done here
// only on the data path; see main function.
bool rgb_to_gray(Png* png, RowInfo* info, uint8_t* data) {
    uint32_t width = info->width;
    uint32_t ct = info->color_type;
    uint32_t red_coeff = png->rgb_to_gray_red_coeff;
    uint32_t green_coeff = png->rgb_to_gray_green_coeff;
    uint32_t blue_coeff = 0x8000 - red_coeff - green_coeff;
    bool nongray = false;
    int src_stride = (ct & 4) ? 4 : 3;
    if (info->bit_depth == 8) {
        bool gamma = png->gamma_from_1 != nullptr &&
                     png->gamma_to_1 != nullptr;
        for (uint32_t i = 0; i < width; ++i) {
            const uint8_t* src = data + i * src_stride;
            uint8_t r = src[0], g = src[1], b = src[2];
            uint8_t gray;
            if (r == g && r == b) {
                gray = (gamma && png->gamma_table != nullptr)
                           ? png->gamma_table[r]
                           : r;
            } else {
                nongray = true;
                if (gamma) {
                    uint32_t sum = red_coeff * png->gamma_to_1[r] +
                                   green_coeff * png->gamma_to_1[g] +
                                   blue_coeff * png->gamma_to_1[b] + 0x4000;
                    gray = png->gamma_from_1[sum >> 15];
                } else {
                    gray = static_cast<uint8_t>(
                        (red_coeff * r + green_coeff * g + blue_coeff * b) >>
                        15);
                }
            }
            uint8_t* dst = data + i * ((ct & 4) ? 2 : 1);
            dst[0] = gray;
            if (ct & 4)
                dst[1] = src[3];
        }
    } else {
        src_stride *= 2;
        bool gamma = png->gamma_16_to_1 != nullptr &&
                     png->gamma_16_from_1 != nullptr;
        int shift = png->gamma_shift;
        for (uint32_t i = 0; i < width; ++i) {
            const uint8_t* src = data + i * src_stride;
            uint16_t r = get16(src), g = get16(src + 2), b = get16(src + 4);
            uint16_t gray;
            if (r == g && r == b) {
                gray = (gamma && png->gamma_16_table != nullptr)
                           ? gamma16_lookup(png->gamma_16_table, shift, src)
                           : r;
            } else {
                nongray = true;
                if (gamma) {
                    uint32_t sum =
                        red_coeff * gamma16_lookup(png->gamma_16_to_1, shift, src) +
                        green_coeff * gamma16_lookup(png->gamma_16_to_1, shift, src + 2) +
                        blue_coeff * gamma16_lookup(png->gamma_16_to_1, shift, src + 4) +
                        0x4000;
                    uint8_t hi = static_cast<uint8_t>(sum >> 23);
                    uint8_t lo = static_cast<uint8_t>((sum >> 15) & 0xff);
                    uint8_t pair[2] = {hi, lo};
                    gray = gamma16_lookup(png->gamma_16_from_1, shift, pair);
                } else {
                    uint32_t sum = red_coeff * r + green_coeff * g +
                                   blue_coeff * b + 0x4000;
                    gray = static_cast<uint16_t>(sum >> 15);
                }
            }
            uint8_t* dst = data + i * ((ct & 4) ? 4 : 2);
            put16(dst, gray);
            if (ct & 4) {
                dst[2] = src[6];
                dst[3] = src[7];
            }
        }
    }
    return nongray;
}

// Gamma-only correction (0x29b71c path). Caller checked tables/ct.
void gamma_only(Png* png, RowInfo* info, uint8_t* data) {
    uint32_t width = info->width;
    int bit_depth = info->bit_depth;
    int shift = png->gamma_shift;
    switch (info->color_type) {
    case 0:
        if (bit_depth == 2) {
            for (uint32_t i = 0; i < width; i += 4) {
                uint8_t byte = data[i >> 2];
                uint8_t out = 0;
                for (int s = 0; s < 4; ++s) {
                    uint32_t v = (byte >> (6 - 2 * s)) & 3;
                    out |= static_cast<uint8_t>(
                        (png->gamma_table[v * 0x55] >> 6) << (6 - 2 * s));
                }
                data[i >> 2] = out;
            }
        } else if (bit_depth == 4) {
            for (uint32_t i = 0; i < width; i += 2) {
                uint8_t byte = data[i >> 1];
                uint32_t hi = png->gamma_table[(byte & 0xf0) | (byte >> 4)] >> 4;
                uint32_t lo = png->gamma_table[(byte & 0xf) * 0x11] >> 4;
                data[i >> 1] = static_cast<uint8_t>((hi << 4) | lo);
            }
        } else if (bit_depth == 8) {
            for (uint32_t i = 0; i < width; ++i)
                data[i] = png->gamma_table[data[i]];
        } else if (bit_depth == 16) {
            for (uint32_t i = 0; i < width; ++i)
                gamma16_apply(png->gamma_16_table, shift, data + 2 * i);
        }
        break;
    case 2:
    case 6: {
        int channels = info->color_type == 6 ? 4 : 3;
        if (bit_depth == 8) {
            for (uint32_t i = 0; i < width; ++i)
                for (int c = 0; c < 3; ++c)
                    data[i * channels + c] =
                        png->gamma_table[data[i * channels + c]];
        } else {
            for (uint32_t i = 0; i < width; ++i)
                for (int c = 0; c < 3; ++c)
                    gamma16_apply(png->gamma_16_table, shift,
                                  data + (i * channels + c) * 2);
        }
        break;
    }
    case 4:
        if (bit_depth == 8) {
            for (uint32_t i = 0; i < width; ++i)
                data[2 * i] = png->gamma_table[data[2 * i]];
        } else {
            for (uint32_t i = 0; i < width; ++i)
                gamma16_apply(png->gamma_16_table, shift, data + 4 * i);
        }
        break;
    default:
        break;
    }
}

} // namespace

namespace {

// Background compositing (0x29b894 path). flags bit 0x2000 selects the
// direct (already gamma-encoded) composite result over gamma_from_1.
void background_composite(Png* png, RowInfo* info, uint8_t* data) {
    uint32_t width = info->width;
    int bit_depth = info->bit_depth;
    int shift = png->gamma_shift;
    bool direct = (png->flags & 0x2000) != 0;
    switch (info->color_type) {
    case 0: {
        // Packed / 8 / 16-bit gray with a transparent gray value.
        uint32_t trans_gray = png->trans_color.gray;
        uint32_t bg_gray = png->background.gray;
        if (bit_depth == 1 || bit_depth == 2 || bit_depth == 4) {
            bool gamma = bit_depth != 1 && png->gamma_table != nullptr;
            for (uint32_t i = 0; i < width; ++i) {
                uint32_t bit_pos = i * bit_depth;
                uint32_t sh = 8 - bit_depth - (bit_pos & 7);
                uint8_t* byte = &data[bit_pos >> 3];
                uint32_t v = (*byte >> sh) & ((1u << bit_depth) - 1);
                uint32_t out;
                if (v == trans_gray) {
                    out = bg_gray;
                } else if (gamma) {
                    uint32_t expanded = bit_depth == 2 ? v * 0x55 : v * 0x11;
                    out = png->gamma_table[expanded] >> (8 - bit_depth);
                } else {
                    continue;
                }
                uint32_t mask = ((1u << bit_depth) - 1) << sh;
                // No masking of the inserted value: an out-of-range
                // background gray spills into neighbouring samples.
                *byte = static_cast<uint8_t>((*byte & ~mask) | (out << sh));
            }
        } else if (bit_depth == 8) {
            for (uint32_t i = 0; i < width; ++i) {
                if (data[i] == (trans_gray & 0xff))
                    data[i] = static_cast<uint8_t>(bg_gray);
                else if (png->gamma_table != nullptr)
                    data[i] = png->gamma_table[data[i]];
            }
        } else if (bit_depth == 16) {
            for (uint32_t i = 0; i < width; ++i) {
                uint8_t* p = data + 2 * i;
                if (get16(p) == trans_gray)
                    put16(p, bg_gray);
                else if (png->gamma_16_table != nullptr)
                    gamma16_apply(png->gamma_16_table, shift, p);
            }
        }
        break;
    }
    case 2: {
        if (bit_depth == 8) {
            for (uint32_t i = 0; i < width; ++i) {
                uint8_t* p = data + 3 * i;
                if (p[0] == png->trans_color.red &&
                    p[1] == png->trans_color.green &&
                    p[2] == png->trans_color.blue) {
                    p[0] = static_cast<uint8_t>(png->background.red);
                    p[1] = static_cast<uint8_t>(png->background.green);
                    p[2] = static_cast<uint8_t>(png->background.blue);
                } else if (png->gamma_table != nullptr) {
                    p[0] = png->gamma_table[p[0]];
                    p[1] = png->gamma_table[p[1]];
                    p[2] = png->gamma_table[p[2]];
                }
            }
        } else {
            for (uint32_t i = 0; i < width; ++i) {
                uint8_t* p = data + 6 * i;
                if (get16(p) == png->trans_color.red &&
                    get16(p + 2) == png->trans_color.green &&
                    get16(p + 4) == png->trans_color.blue) {
                    put16(p, png->background.red);
                    put16(p + 2, png->background.green);
                    put16(p + 4, png->background.blue);
                } else if (png->gamma_16_table != nullptr) {
                    gamma16_apply(png->gamma_16_table, shift, p);
                    gamma16_apply(png->gamma_16_table, shift, p + 2);
                    gamma16_apply(png->gamma_16_table, shift, p + 4);
                }
            }
        }
        break;
    }
    case 4:
    case 6: {
        int channels = info->color_type == 6 ? 4 : 2;
        int color_channels = channels - 1;
        uint16_t bg[3] = {png->background.red, png->background.green,
                          png->background.blue};
        uint16_t bg1[3] = {png->background_1.red, png->background_1.green,
                           png->background_1.blue};
        if (info->color_type == 4) {
            bg[0] = png->background.gray;
            bg1[0] = png->background_1.gray;
        }
        if (bit_depth == 8) {
            bool gamma = png->gamma_table != nullptr &&
                         png->gamma_from_1 != nullptr &&
                         png->gamma_to_1 != nullptr;
            for (uint32_t i = 0; i < width; ++i) {
                uint8_t* p = data + i * channels;
                uint8_t alpha = p[color_channels];
                if (alpha == 0xff) {
                    if (gamma)
                        for (int c = 0; c < color_channels; ++c)
                            p[c] = png->gamma_table[p[c]];
                } else if (alpha == 0) {
                    for (int c = 0; c < color_channels; ++c)
                        p[c] = static_cast<uint8_t>(bg[c]);
                } else if (gamma) {
                    for (int c = 0; c < color_channels; ++c) {
                        uint32_t t = div255(
                            static_cast<uint32_t>(png->gamma_to_1[p[c]]) *
                                alpha +
                            static_cast<uint32_t>(alpha ^ 0xff) * bg1[c]);
                        p[c] = direct ? static_cast<uint8_t>(t)
                                      : png->gamma_from_1[t & 0xff];
                    }
                } else {
                    for (int c = 0; c < color_channels; ++c)
                        p[c] = composite8(p[c], alpha, bg[c]);
                }
            }
        } else {
            bool gamma = png->gamma_16_table != nullptr &&
                         png->gamma_16_from_1 != nullptr &&
                         png->gamma_16_to_1 != nullptr;
            for (uint32_t i = 0; i < width; ++i) {
                uint8_t* p = data + i * channels * 2;
                uint16_t alpha = get16(p + color_channels * 2);
                if (alpha == 0xffff) {
                    if (gamma)
                        for (int c = 0; c < color_channels; ++c)
                            gamma16_apply(png->gamma_16_table, shift, p + 2 * c);
                } else if (alpha == 0) {
                    for (int c = 0; c < color_channels; ++c)
                        put16(p + 2 * c, bg[c]);
                } else if (gamma) {
                    for (int c = 0; c < color_channels; ++c) {
                        uint32_t fg = gamma16_lookup(png->gamma_16_to_1, shift,
                                                     p + 2 * c);
                        uint32_t t = fg * alpha +
                                     static_cast<uint32_t>(alpha ^ 0xffff) *
                                         bg1[c] +
                                     0x8000;
                        t += t >> 16;
                        uint16_t out;
                        if (direct) {
                            out = static_cast<uint16_t>(t >> 16);
                        } else {
                            uint8_t pair[2] = {
                                static_cast<uint8_t>(t >> 24),
                                static_cast<uint8_t>((t >> 16) & 0xff)};
                            out = gamma16_lookup(png->gamma_16_from_1, shift,
                                                 pair);
                        }
                        put16(p + 2 * c, out);
                    }
                } else {
                    for (int c = 0; c < color_channels; ++c) {
                        uint32_t t = static_cast<uint32_t>(get16(p + 2 * c)) *
                                         alpha +
                                     static_cast<uint32_t>(alpha ^ 0xffff) *
                                         bg[c];
                        put16(p + 2 * c, div65535(t));
                    }
                }
            }
        }
        break;
    }
    default:
        break;
    }
}

} // namespace

extern "C" {

// 0x29B050 png_do_read_transformations. Order of stages as compiled:
// expand, strip-alpha (no background), rgb_to_gray, gray_to_rgb,
// background, gamma, strip-alpha (with background), encode alpha,
// scale/strip 16, quantize, expand 16, gray_to_rgb (mode 0x800),
// invert mono, invert alpha, shift, packing, palette index check,
// bgr, packswap, filler, swap alpha, swap, user transform. TERAMATI.
void png_do_read_transformations(Png* png, RowInfo* info) {
    uint8_t* row = png->row_buf;
    if (row == nullptr) {
        png_error(png, "NULL row buffer");
        return;
    }
    if ((png->flags & 0x4040) == 0x4000) {
        png_error(png, "Uninitialized row");
        return;
    }
    uint8_t* data = row + 1;
    uint32_t trans = png->transformations;

    if (trans & 0x1000) {
        if (info->color_type == 3) {
            expand_palette(png, info, row);
        } else {
            const Color16* trans_color =
                ((trans & 0x2000000) && png->num_trans != 0)
                    ? &png->trans_color
                    : nullptr;
            png_do_expand(info, data, trans_color);
        }
    }

    trans = png->transformations;
    if ((trans & 0x40080) == 0x40000 && (info->color_type | 2) == 6) {
        png_do_strip_channel(info, data, 0);
        trans = png->transformations;
    }

    if ((trans & 0x600000) && (info->color_type & 3) == 2) {
        bool nongray = rgb_to_gray(png, info, data);
        uint32_t channels = static_cast<uint8_t>(info->channels - 2);
        info->color_type &= static_cast<uint8_t>(~2);
        uint32_t pixel_depth = info->bit_depth * channels;
        info->pixel_depth = static_cast<uint8_t>(pixel_depth);
        info->channels = static_cast<uint8_t>(channels);
        info->rowbytes = rowbytes_for(pixel_depth, 0xff, info->width);
        if (nongray) {
            png->rgb_to_gray_status = 1;
            trans = png->transformations;
            if ((trans & 0x600000) == 0x400000)
                png_warning(png, "png_do_rgb_to_gray found nongray pixel");
            trans = png->transformations;
            if ((trans & 0x600000) == 0x200000) {
                png_error(png, "png_do_rgb_to_gray found nongray pixel");
                return;
            }
        }
        trans = png->transformations;
    }

    if ((trans & 0x4000) && !(png->mode & 0x800)) {
        png_do_gray_to_rgb(info, data);
        trans = png->transformations;
    }

    if (trans & 0x80)
        background_composite(png, info, data);

    // Gamma-only stage.
    trans = png->transformations;
    if ((trans & 0x60002000) == 0x2000) {
        bool skip = false;
        if (trans & 0x80) {
            if (png->num_trans != 0 || (png->color_type & 4))
                skip = true;
        }
        if (!skip && png->color_type != 3) {
            int bit_depth = info->bit_depth;
            bool tables = (png->gamma_table != nullptr && bit_depth < 9) ||
                          (png->gamma_16_table != nullptr && bit_depth == 16);
            if (tables && info->color_type <= 6)
                gamma_only(png, info, data);
        }
    }

    trans = png->transformations;
    if ((0x40080 & ~trans) == 0 && (info->color_type | 2) == 6) {
        png_do_strip_channel(info, data, 0);
        trans = png->transformations;
    }

    // Encode alpha (0x29b9ac): alpha through gamma_from_1 tables.
    if ((trans & 0x800000) && (info->color_type & 4)) {
        bool done = false;
        if (info->bit_depth == 8 && png->gamma_from_1 != nullptr) {
            int stride = (info->color_type & 2) ? 4 : 2;
            for (uint32_t i = 0; i < info->width; ++i) {
                uint8_t* p = &data[i * stride + stride - 1];
                *p = png->gamma_from_1[*p];
            }
            done = true;
        } else if (info->bit_depth == 16 &&
                   png->gamma_16_from_1 != nullptr) {
            int stride = (info->color_type & 2) ? 8 : 4;
            for (uint32_t i = 0; i < info->width; ++i)
                gamma16_apply(png->gamma_16_from_1, png->gamma_shift,
                              data + i * stride + stride - 2);
            done = true;
        }
        if (!done)
            png_warning(png, "png_do_encode_alpha: unexpected call");
        trans = png->transformations;
    }

    // Scale 16 to 8 (0x29c058).
    if ((trans & 0x4000000) && info->bit_depth == 16) {
        if (info->rowbytes >= 1) {
            for (std::size_t i = 0; i + 1 < info->rowbytes + 1; i += 2) {
                int hi = data[i], lo = data[i + 1];
                int d = lo - hi;
                int t = (d << 16) - d + 0x7fff80;
                data[i / 2] = static_cast<uint8_t>(hi + (t >> 24));
            }
        }
        info->bit_depth = 8;
        info->pixel_depth = static_cast<uint8_t>(info->channels * 8);
        info->rowbytes = static_cast<std::size_t>(info->width) * info->channels;
        trans = png->transformations;
    }
    // Strip 16 to 8 (0x29c0dc): keep high bytes.
    if ((trans & 0x400) && info->bit_depth == 16) {
        if (info->rowbytes >= 1) {
            std::size_t n = (info->rowbytes + 1) / 2;
            for (std::size_t i = 0; i < n; ++i)
                data[i] = data[2 * i];
        }
        info->bit_depth = 8;
        info->pixel_depth = static_cast<uint8_t>(info->channels * 8);
        info->rowbytes = static_cast<std::size_t>(info->width) * info->channels;
        trans = png->transformations;
    }

    // Quantize (0x29c13c).
    if (trans & 0x40) {
        bool lookup_path = false;
        if (info->bit_depth == 8) {
            if (png->palette_lookup != nullptr &&
                (info->color_type == 2 || info->color_type == 6)) {
                int stride = info->color_type == 6 ? 4 : 3;
                for (uint32_t i = 0; i < info->width; ++i) {
                    const uint8_t* p = data + i * stride;
                    uint32_t idx = ((p[0] >> 3) << 10) | ((p[1] >> 3) << 5) |
                                   (p[2] >> 3);
                    data[i] = png->palette_lookup[idx];
                }
                lookup_path = true;
            } else if (png->quantize_index != nullptr &&
                       info->color_type == 3) {
                for (uint32_t i = 0; i < info->width; ++i)
                    data[i] = png->quantize_index[data[i]];
            }
        }
        if (lookup_path) {
            uint32_t bit_depth = info->width == 0 ? 8 : info->bit_depth;
            info->color_type = 3;
            info->channels = 1;
            info->pixel_depth = static_cast<uint8_t>(bit_depth);
            info->rowbytes = rowbytes_for(bit_depth, 0xff, info->width);
        }
        if (info->rowbytes == 0) {
            png_error(png, "png_do_quantize returned rowbytes=0");
            return;
        }
        trans = png->transformations;
    }

    // Expand 8 to 16 (0x29c294).
    if ((trans & 0x200) && info->bit_depth == 8 && info->color_type != 3) {
        if (info->rowbytes >= 1) {
            for (std::size_t i = info->rowbytes; i-- > 0;) {
                data[2 * i] = data[i];
                data[2 * i + 1] = data[i];
            }
        }
        info->rowbytes *= 2;
        info->bit_depth = 16;
        info->pixel_depth = static_cast<uint8_t>(info->channels * 16);
        trans = png->transformations;
    }

    if ((trans & 0x4000) && (png->mode & 0x800)) {
        png_do_gray_to_rgb(info, data);
        trans = png->transformations;
    }
    if (trans & 0x20) {
        png_do_invert(info, data);
        trans = png->transformations;
    }
    // Invert alpha (0x29c348).
    if (trans & 0x80000) {
        if (info->color_type == 4 || info->color_type == 6) {
            int channels = info->color_type == 6 ? 4 : 2;
            int sample_bytes = info->bit_depth == 8 ? 1 : 2;
            int stride = channels * sample_bytes;
            for (uint32_t i = 0; i < info->width; ++i) {
                uint8_t* p = data + i * stride + stride - sample_bytes;
                for (int b = 0; b < sample_bytes; ++b)
                    p[b] = static_cast<uint8_t>(~p[b]);
            }
        }
        trans = png->transformations;
    }

    // Shift (0x29c4f0): right-shift samples to significant bits.
    if ((trans & 0x8) && info->color_type != 3) {
        int bit_depth = info->bit_depth;
        int shifts[4] = {0, 0, 0, 0};
        int count;
        if (info->color_type & 2) {
            shifts[0] = bit_depth - png->shift.red;
            shifts[1] = bit_depth - png->shift.green;
            shifts[2] = bit_depth - png->shift.blue;
            count = 3;
        } else {
            shifts[0] = bit_depth - png->shift.gray;
            count = 1;
        }
        if (info->color_type & 4)
            shifts[count++] = bit_depth - png->shift.alpha;
        bool any = false;
        for (int i = 0; i < count; ++i) {
            if (shifts[i] >= 1 && shifts[i] < bit_depth)
                any = true;
            else
                shifts[i] = 0;
        }
        if (any) {
            if (bit_depth == 2) {
                for (std::size_t i = 0; i < info->rowbytes; ++i)
                    data[i] = static_cast<uint8_t>((data[i] >> 1) & 0x55);
            } else if (bit_depth == 4) {
                uint32_t mask = (0xf >> shifts[0]) |
                                ((0xf >> shifts[0]) << 4);
                for (std::size_t i = 0; i < info->rowbytes; ++i)
                    data[i] = static_cast<uint8_t>((data[i] >> shifts[0]) &
                                                   mask);
            } else if (bit_depth == 8) {
                for (std::size_t i = 0; i < info->rowbytes; ++i)
                    data[i] = static_cast<uint8_t>(data[i] >> shifts[i % count]);
            } else if (bit_depth == 16) {
                for (std::size_t i = 0; i + 1 < info->rowbytes + 1; i += 2) {
                    uint16_t v = get16(data + i);
                    put16(data + i, v >> shifts[(i / 2) % count]);
                }
            }
        }
        trans = png->transformations;
    }

    // Packing (0x29d03c): unpack 1/2/4-bit samples to bytes.
    if ((trans & 0x4) && info->bit_depth <= 7) {
        int bit_depth = info->bit_depth;
        if (bit_depth == 1 || bit_depth == 2 || bit_depth == 4) {
            for (uint32_t i = info->width; i-- > 0;) {
                uint32_t bit_pos = i * bit_depth;
                uint32_t sh = 8 - bit_depth - (bit_pos & 7);
                data[i] = static_cast<uint8_t>(
                    (data[bit_pos >> 3] >> sh) & ((1u << bit_depth) - 1));
            }
        }
        info->bit_depth = 8;
        info->pixel_depth = static_cast<uint8_t>(info->channels * 8);
        info->rowbytes =
            static_cast<std::size_t>(info->width) * info->channels;
        trans = png->transformations;
    }

    if (info->color_type == 3 && png->num_palette_max >= 0)
        png_do_check_palette_indexes(png, info);

    trans = png->transformations;
    if (trans & 0x1) {
        png_do_bgr(info, data);
        trans = png->transformations;
    }
    if (trans & 0x10000) {
        png_do_packswap(info, data);
        trans = png->transformations;
    }

    // Filler / add alpha (0x29d1d4).
    if ((trans & 0x8000) &&
        (info->color_type == 0 || info->color_type == 2) &&
        (info->bit_depth == 8 || info->bit_depth == 16)) {
        int channels = info->color_type == 2 ? 3 : 1;
        int sample_bytes = info->bit_depth / 8;
        int src_stride = channels * sample_bytes;
        int dst_stride = src_stride + sample_bytes;
        // Batch55: bit 0x80 = filler AFTER (at_start bila
        // bit clear), pola TERAMATI write transformations
        // L20 at_start = 1 & ~(flags>>7). Model lama
        // terbalik tapi terkompensasi arg add_alpha
        // terbalik di L18: piksel sama, snapshot flags
        // beda (batch54 direct7 orig flags=007050ca rev
        // 0070504a). set_filler flags==1 -> bit set
        // terverifikasi lib2, tidak diubah.
        bool at_start = (png->flags & 0x80) == 0;
        for (uint32_t i = info->width; i-- > 0;) {
            uint8_t* src = data + i * src_stride;
            uint8_t* dst = data + i * dst_stride;
            uint8_t sample[8];
            std::memcpy(sample, src, src_stride);
            if (at_start) {
                put16(dst, png->filler);
                if (sample_bytes == 1)
                    dst[0] = static_cast<uint8_t>(png->filler);
                std::memcpy(dst + sample_bytes, sample, src_stride);
            } else {
                std::memcpy(dst, sample, src_stride);
                if (sample_bytes == 1)
                    dst[src_stride] = static_cast<uint8_t>(png->filler);
                else
                    put16(dst + src_stride, png->filler);
            }
        }
        info->channels = static_cast<uint8_t>(channels + 1);
        info->pixel_depth =
            static_cast<uint8_t>(info->bit_depth * (channels + 1));
        info->rowbytes =
            static_cast<std::size_t>(info->width) * dst_stride;
        trans = png->transformations;
    }

    // Swap alpha (0x29d4dc): rotate alpha sample to the front.
    if (trans & 0x20000) {
        if (info->color_type == 4 || info->color_type == 6) {
            int channels = info->color_type == 6 ? 4 : 2;
            int sample_bytes = info->bit_depth == 8 ? 1 : 2;
            int stride = channels * sample_bytes;
            for (uint32_t i = 0; i < info->width; ++i) {
                uint8_t* p = data + i * stride;
                uint8_t tmp[8];
                std::memcpy(tmp, p, stride);
                std::memcpy(p, tmp + stride - sample_bytes, sample_bytes);
                std::memcpy(p + sample_bytes, tmp, stride - sample_bytes);
            }
        }
        trans = png->transformations;
    }

    if (trans & 0x10) {
        png_do_swap(info, data);
        trans = png->transformations;
    }

    // User transform (0x29d724).
    if (trans & 0x100000) {
        if (png->read_user_transform_fn != nullptr)
            png->read_user_transform_fn(png, info, data);
        if (png->user_transform_depth != 0)
            info->bit_depth = png->user_transform_depth;
        if (png->user_transform_channels != 0)
            info->channels = png->user_transform_channels;
        uint32_t pixel_depth = info->bit_depth * info->channels;
        info->pixel_depth = static_cast<uint8_t>(pixel_depth);
        info->rowbytes = rowbytes_for(pixel_depth, 0xff, info->width);
    }
}

} // extern "C"
