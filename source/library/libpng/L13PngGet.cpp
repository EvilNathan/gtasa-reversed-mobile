#include "L13PngGet.h"

#include <cstdlib> // atof (PLT atof@LIBC, TERAMATI)

// pngget.c reimplementation; see L13PngGet.h for status/labels.
// Every offset, valid bit, constant and null-check below is
// TERAMATI from the disassembly; upstream libpng was used only
// for field/signature names (INFERENSI). Shortcut: shared
// helpers for the x/y and cHRM repetitions where the original
// repeats identical code; observable behaviour is unchanged.

// ---- externals (other libpng TUs, PLT relocations TERAMATI) -----
extern "C" {
// pngrutil.c 0x28E2B8: *res = a*b/divisor, nonzero on success.
int32 png_muldiv(int32* res, int32 a, int32 b, int32 divisor);
// pngrutil.c 0x28EFF8: png_muldiv with warning, returns result.
int32 png_muldiv_warn(png_struct_def* png_ptr, int32 a, int32 b,
                      int32 divisor);
// pngrutil.c 0x28EFB0: double -> png_fixed_point (x100000).
int32 png_fixed(png_struct_def* png_ptr, double fp,
                const char* name);
// pngerror.c 0x290610.
void png_warning(png_struct_def* png_ptr, const char* message);
// png.c 0x28E330.
void png_check_IHDR(png_struct_def* png_ptr, uint32 width,
                    uint32 height, int32 bit_depth, int32 color_type,
                    int32 interlace_type, int32 compression_type,
                    int32 filter_type);
}

namespace {
// PNG_INFO_* bits tested in this chunk (TERAMATI).
constexpr uint32 kInfoGama = 0x0001; // via color_valid bit0
constexpr uint32 kInfoChrm = 0x0002; // gate: color_valid bit1 (TERAMATI)
constexpr uint32 kInfoChrmRet = 0x0004; // return cHRM family (TERAMATI disasm: mov w0,#4)
constexpr uint32 kInfoSbit = 0x0002;
constexpr uint32 kInfoPlte = 0x0008;
constexpr uint32 kInfoTrns = 0x0010;
constexpr uint32 kInfoBkgd = 0x0020;
constexpr uint32 kInfoHist = 0x0040;
constexpr uint32 kInfoPhys = 0x0080;
constexpr uint32 kInfoOffs = 0x0100;
constexpr uint32 kInfoTime = 0x0200;
constexpr uint32 kInfoPcal = 0x0400;
constexpr uint32 kInfoSrgb = 0x0800;
constexpr uint32 kInfoIccp = 0x1000;
constexpr uint32 kInfoScal = 0x4000;
constexpr uint32 kInfoExif = 0x10000;

// Rodata doubles TERAMATI: 0x7147A0, 0x715D20, 0x715D28.
constexpr double kFixedScale = 1e-5;     // png_fixed_point -> double
constexpr double kMicronsToInches = 3.937e-5;
constexpr double kMetersToInches = 0.0254;

bool PhysValid(png_struct_def* png_ptr, png_info_def* info_ptr) {
    return png_ptr != nullptr && info_ptr != nullptr &&
           (info_ptr->valid & kInfoPhys) != 0;
}
bool OffsValid(png_struct_def* png_ptr, png_info_def* info_ptr) {
    return png_ptr != nullptr && info_ptr != nullptr &&
           (info_ptr->valid & kInfoOffs) != 0;
}

// png_get_pixels_per_inch / _x_ / _y_ tail (TERAMATI): a set
// sign bit in a valid ppm returns 0 without calling png_muldiv;
// otherwise png_muldiv(&res, ppm, 127, 5000), 0 if it fails.
uint32 PixelsPerInch(bool have, uint32 ppm) {
    if (have && (ppm & 0x80000000u) != 0)
        return 0;
    int32 res = 0; // original leaves res uninitialised on failure
    const int32 ok =
        png_muldiv(&res, have ? static_cast<int32>(ppm) : 0, 127, 5000);
    return ok != 0 ? static_cast<uint32>(res) : 0;
}

// png_get_pHYs / png_get_pHYs_dpi body (TERAMATI): returns 0
// when valid but all three outputs are null. The dpi unit
// conversion only happens inside the unit_type != NULL branch.
uint32 GetPhys(png_struct_def* png_ptr, png_info_def* info_ptr,
               uint32* res_x, uint32* res_y, int32* unit_type, bool dpi) {
    if (!PhysValid(png_ptr, info_ptr))
        return 0;
    uint32 ret = 0;
    if (res_x != nullptr) {
        *res_x = info_ptr->x_pixels_per_unit;
        ret = kInfoPhys;
    }
    if (res_y != nullptr) {
        *res_y = info_ptr->y_pixels_per_unit;
        ret = kInfoPhys;
    }
    if (unit_type != nullptr) {
        *unit_type = info_ptr->phys_unit_type;
        if (dpi && info_ptr->phys_unit_type == 1) {
            if (res_x != nullptr)
                *res_x = static_cast<uint32>(
                    static_cast<double>(*res_x) * kMetersToInches + 0.5);
            if (res_y != nullptr)
                *res_y = static_cast<uint32>(
                    static_cast<double>(*res_y) * kMetersToInches + 0.5);
        }
        ret = kInfoPhys;
    }
    return ret;
}

void StoreFixed(double* out, int32 fixed) {
    if (out != nullptr)
        *out = static_cast<double>(fixed) * kFixedScale;
}
void StoreFixed(int32* out, int32 fixed) {
    if (out != nullptr)
        *out = fixed;
}
} // namespace

extern "C" {

uint32 png_get_valid(png_struct_def* png_ptr, png_info_def* info_ptr,
                     uint32 flag) { // 0x2915A8
    if (png_ptr == nullptr || info_ptr == nullptr)
        return 0;
    return info_ptr->valid & flag;
}

std::size_t png_get_rowbytes(png_struct_def* png_ptr,
                             png_info_def* info_ptr) { // 0x2915C4
    if (png_ptr == nullptr || info_ptr == nullptr)
        return 0;
    return info_ptr->rowbytes;
}

uint8** png_get_rows(png_struct_def* png_ptr,
                     png_info_def* info_ptr) { // 0x2915DC
    if (png_ptr == nullptr || info_ptr == nullptr)
        return nullptr;
    return info_ptr->row_pointers;
}

uint32 png_get_image_width(png_struct_def* png_ptr,
                           png_info_def* info_ptr) { // 0x2915F4
    if (png_ptr == nullptr || info_ptr == nullptr)
        return 0;
    return info_ptr->width;
}

uint32 png_get_image_height(png_struct_def* png_ptr,
                            png_info_def* info_ptr) { // 0x29160C
    if (png_ptr == nullptr || info_ptr == nullptr)
        return 0;
    return info_ptr->height;
}

int32 png_get_bit_depth(png_struct_def* png_ptr,
                        png_info_def* info_ptr) { // 0x291624
    if (png_ptr == nullptr || info_ptr == nullptr)
        return 0;
    return info_ptr->bit_depth;
}

int32 png_get_color_type(png_struct_def* png_ptr,
                         png_info_def* info_ptr) { // 0x29163C
    if (png_ptr == nullptr || info_ptr == nullptr)
        return 0;
    return info_ptr->color_type;
}

int32 png_get_filter_type(png_struct_def* png_ptr,
                          png_info_def* info_ptr) { // 0x291654
    if (png_ptr == nullptr || info_ptr == nullptr)
        return 0;
    return info_ptr->filter_type;
}

int32 png_get_interlace_type(png_struct_def* png_ptr,
                             png_info_def* info_ptr) { // 0x29166C
    if (png_ptr == nullptr || info_ptr == nullptr)
        return 0;
    return info_ptr->interlace_type;
}

int32 png_get_compression_type(png_struct_def* png_ptr,
                               png_info_def* info_ptr) { // 0x291684
    if (png_ptr == nullptr || info_ptr == nullptr)
        return 0;
    return info_ptr->compression_type;
}

uint32 png_get_x_pixels_per_meter(png_struct_def* png_ptr,
                                  png_info_def* info_ptr) { // 0x29169C
    if (!PhysValid(png_ptr, info_ptr) || info_ptr->phys_unit_type != 1)
        return 0;
    return info_ptr->x_pixels_per_unit;
}

uint32 png_get_y_pixels_per_meter(png_struct_def* png_ptr,
                                  png_info_def* info_ptr) { // 0x2916D8
    if (!PhysValid(png_ptr, info_ptr) || info_ptr->phys_unit_type != 1)
        return 0;
    return info_ptr->y_pixels_per_unit;
}

uint32 png_get_pixels_per_meter(png_struct_def* png_ptr,
                                png_info_def* info_ptr) { // 0x291714
    if (!PhysValid(png_ptr, info_ptr) || info_ptr->phys_unit_type != 1 ||
        info_ptr->x_pixels_per_unit != info_ptr->y_pixels_per_unit)
        return 0;
    return info_ptr->x_pixels_per_unit;
}

float png_get_pixel_aspect_ratio(png_struct_def* png_ptr,
                                 png_info_def* info_ptr) { // 0x291744
    // Single-precision division, float return (TERAMATI).
    if (!PhysValid(png_ptr, info_ptr) ||
        info_ptr->x_pixels_per_unit == 0)
        return 0.0f;
    return static_cast<float>(info_ptr->y_pixels_per_unit) /
           static_cast<float>(info_ptr->x_pixels_per_unit);
}

int32 png_get_pixel_aspect_ratio_fixed(png_struct_def* png_ptr,
                                       png_info_def* info_ptr) { // 0x291774
    if (!PhysValid(png_ptr, info_ptr))
        return 0;
    const uint32 x = info_ptr->x_pixels_per_unit;
    const int32 y = static_cast<int32>(info_ptr->y_pixels_per_unit);
    if (x == 0 || (x & 0x80000000u) != 0 || y < 1)
        return 0;
    int32 res = 0;
    const int32 ok = png_muldiv(&res, y, 100000, static_cast<int32>(x));
    return ok != 0 ? res : 0;
}

int32 png_get_x_offset_microns(png_struct_def* png_ptr,
                               png_info_def* info_ptr) { // 0x2917D4
    if (!OffsValid(png_ptr, info_ptr) || info_ptr->offset_unit_type != 1)
        return 0;
    return info_ptr->x_offset;
}

int32 png_get_y_offset_microns(png_struct_def* png_ptr,
                               png_info_def* info_ptr) { // 0x291810
    if (!OffsValid(png_ptr, info_ptr) || info_ptr->offset_unit_type != 1)
        return 0;
    return info_ptr->y_offset;
}

int32 png_get_x_offset_pixels(png_struct_def* png_ptr,
                              png_info_def* info_ptr) { // 0x29184C
    if (!OffsValid(png_ptr, info_ptr) || info_ptr->offset_unit_type != 0)
        return 0;
    return info_ptr->x_offset;
}

int32 png_get_y_offset_pixels(png_struct_def* png_ptr,
                              png_info_def* info_ptr) { // 0x291884
    if (!OffsValid(png_ptr, info_ptr) || info_ptr->offset_unit_type != 0)
        return 0;
    return info_ptr->y_offset;
}

uint32 png_get_pixels_per_inch(png_struct_def* png_ptr,
                               png_info_def* info_ptr) { // 0x2918BC
    const bool have = PhysValid(png_ptr, info_ptr) &&
                      info_ptr->phys_unit_type == 1 &&
                      info_ptr->x_pixels_per_unit ==
                          info_ptr->y_pixels_per_unit;
    return PixelsPerInch(have, have ? info_ptr->x_pixels_per_unit : 0);
}

uint32 png_get_x_pixels_per_inch(png_struct_def* png_ptr,
                                 png_info_def* info_ptr) { // 0x29192C
    const bool have = PhysValid(png_ptr, info_ptr) &&
                      info_ptr->phys_unit_type == 1;
    return PixelsPerInch(have, have ? info_ptr->x_pixels_per_unit : 0);
}

uint32 png_get_y_pixels_per_inch(png_struct_def* png_ptr,
                                 png_info_def* info_ptr) { // 0x291990
    const bool have = PhysValid(png_ptr, info_ptr) &&
                      info_ptr->phys_unit_type == 1;
    return PixelsPerInch(have, have ? info_ptr->y_pixels_per_unit : 0);
}

int32 png_get_x_offset_inches_fixed(png_struct_def* png_ptr,
                                    png_info_def* info_ptr) { // 0x2919F4
    // Tail-call png_muldiv_warn even when png/info is null.
    int32 offset = 0;
    if (OffsValid(png_ptr, info_ptr) && info_ptr->offset_unit_type == 1)
        offset = info_ptr->x_offset;
    return png_muldiv_warn(png_ptr, offset, 500, 127);
}

int32 png_get_y_offset_inches_fixed(png_struct_def* png_ptr,
                                    png_info_def* info_ptr) { // 0x291A30
    int32 offset = 0;
    if (OffsValid(png_ptr, info_ptr) && info_ptr->offset_unit_type == 1)
        offset = info_ptr->y_offset;
    return png_muldiv_warn(png_ptr, offset, 500, 127);
}

float png_get_x_offset_inches(png_struct_def* png_ptr,
                              png_info_def* info_ptr) { // 0x291A6C
    if (!OffsValid(png_ptr, info_ptr) || info_ptr->offset_unit_type != 1)
        return 0.0f;
    return static_cast<float>(static_cast<double>(info_ptr->x_offset) *
                              kMicronsToInches);
}

float png_get_y_offset_inches(png_struct_def* png_ptr,
                              png_info_def* info_ptr) { // 0x291AAC
    if (!OffsValid(png_ptr, info_ptr) || info_ptr->offset_unit_type != 1)
        return 0.0f;
    return static_cast<float>(static_cast<double>(info_ptr->y_offset) *
                              kMicronsToInches);
}

uint32 png_get_pHYs_dpi(png_struct_def* png_ptr, png_info_def* info_ptr,
                        uint32* res_x, uint32* res_y,
                        int32* unit_type) { // 0x291AEC
    return GetPhys(png_ptr, info_ptr, res_x, res_y, unit_type, true);
}

int32 png_get_channels(png_struct_def* png_ptr,
                       png_info_def* info_ptr) { // 0x291B9C
    if (png_ptr == nullptr || info_ptr == nullptr)
        return 0;
    return info_ptr->channels;
}

uint8* png_get_signature(png_struct_def* png_ptr,
                         png_info_def* info_ptr) { // 0x291BB4
    if (png_ptr == nullptr || info_ptr == nullptr)
        return nullptr;
    return info_ptr->signature;
}

uint32 png_get_bKGD(png_struct_def* png_ptr, png_info_def* info_ptr,
                    png_color_16** background) { // 0x291BC8
    if (png_ptr == nullptr || info_ptr == nullptr ||
        background == nullptr || (info_ptr->valid & kInfoBkgd) == 0)
        return 0;
    *background = &info_ptr->background;
    return kInfoBkgd;
}

uint32 png_get_cHRM(png_struct_def* png_ptr, png_info_def* info_ptr,
                    double* white_x, double* white_y, double* red_x,
                    double* red_y, double* green_x, double* green_y,
                    double* blue_x, double* blue_y) { // 0x291BF8
    if (png_ptr == nullptr || info_ptr == nullptr ||
        (info_ptr->color_valid & kInfoChrm) == 0)
        return 0;
    StoreFixed(white_x, info_ptr->x_white);
    StoreFixed(white_y, info_ptr->y_white);
    StoreFixed(red_x, info_ptr->x_red);
    StoreFixed(red_y, info_ptr->y_red);
    StoreFixed(green_x, info_ptr->x_green);
    StoreFixed(green_y, info_ptr->y_green);
    StoreFixed(blue_x, info_ptr->x_blue);
    StoreFixed(blue_y, info_ptr->y_blue);
    return kInfoChrmRet;
}

uint32 png_get_cHRM_XYZ(png_struct_def* png_ptr, png_info_def* info_ptr,
                        double* red_X, double* red_Y, double* red_Z,
                        double* green_X, double* green_Y, double* green_Z,
                        double* blue_X, double* blue_Y,
                        double* blue_Z) { // 0x291D28
    if (png_ptr == nullptr || info_ptr == nullptr ||
        (info_ptr->color_valid & kInfoChrm) == 0)
        return 0;
    StoreFixed(red_X, info_ptr->red_X);
    StoreFixed(red_Y, info_ptr->red_Y);
    StoreFixed(red_Z, info_ptr->red_Z);
    StoreFixed(green_X, info_ptr->green_X);
    StoreFixed(green_Y, info_ptr->green_Y);
    StoreFixed(green_Z, info_ptr->green_Z);
    StoreFixed(blue_X, info_ptr->blue_X);
    StoreFixed(blue_Y, info_ptr->blue_Y);
    StoreFixed(blue_Z, info_ptr->blue_Z);
    return kInfoChrmRet;
}

uint32 png_get_cHRM_XYZ_fixed(png_struct_def* png_ptr,
                              png_info_def* info_ptr, int32* red_X,
                              int32* red_Y, int32* red_Z, int32* green_X,
                              int32* green_Y, int32* green_Z,
                              int32* blue_X, int32* blue_Y,
                              int32* blue_Z) { // 0x291E7C
    if (png_ptr == nullptr || info_ptr == nullptr ||
        (info_ptr->color_valid & kInfoChrm) == 0)
        return 0;
    StoreFixed(red_X, info_ptr->red_X);
    StoreFixed(red_Y, info_ptr->red_Y);
    StoreFixed(red_Z, info_ptr->red_Z);
    StoreFixed(green_X, info_ptr->green_X);
    StoreFixed(green_Y, info_ptr->green_Y);
    StoreFixed(green_Z, info_ptr->green_Z);
    StoreFixed(blue_X, info_ptr->blue_X);
    StoreFixed(blue_Y, info_ptr->blue_Y);
    StoreFixed(blue_Z, info_ptr->blue_Z);
    return kInfoChrmRet;
}

uint32 png_get_cHRM_fixed(png_struct_def* png_ptr, png_info_def* info_ptr,
                          int32* white_x, int32* white_y, int32* red_x,
                          int32* red_y, int32* green_x, int32* green_y,
                          int32* blue_x, int32* blue_y) { // 0x291F1C
    if (png_ptr == nullptr || info_ptr == nullptr ||
        (info_ptr->color_valid & kInfoChrm) == 0)
        return 0;
    StoreFixed(white_x, info_ptr->x_white);
    StoreFixed(white_y, info_ptr->y_white);
    StoreFixed(red_x, info_ptr->x_red);
    StoreFixed(red_y, info_ptr->y_red);
    StoreFixed(green_x, info_ptr->x_green);
    StoreFixed(green_y, info_ptr->y_green);
    StoreFixed(blue_x, info_ptr->x_blue);
    StoreFixed(blue_y, info_ptr->y_blue);
    return kInfoChrmRet;
}

uint32 png_get_gAMA_fixed(png_struct_def* png_ptr, png_info_def* info_ptr,
                          int32* file_gamma) { // 0x291FAC
    if (png_ptr == nullptr || info_ptr == nullptr ||
        file_gamma == nullptr ||
        (info_ptr->color_valid & kInfoGama) == 0)
        return 0;
    *file_gamma = info_ptr->gamma_fixed;
    return kInfoGama;
}

uint32 png_get_gAMA(png_struct_def* png_ptr, png_info_def* info_ptr,
                    double* file_gamma) { // 0x291FDC
    if (png_ptr == nullptr || info_ptr == nullptr ||
        file_gamma == nullptr ||
        (info_ptr->color_valid & kInfoGama) == 0)
        return 0;
    *file_gamma = static_cast<double>(info_ptr->gamma_fixed) * kFixedScale;
    return kInfoGama;
}

uint32 png_get_sRGB(png_struct_def* png_ptr, png_info_def* info_ptr,
                    int32* file_sRGB_intent) { // 0x292020
    if (png_ptr == nullptr || info_ptr == nullptr ||
        file_sRGB_intent == nullptr ||
        (info_ptr->valid & kInfoSrgb) == 0)
        return 0;
    *file_sRGB_intent = info_ptr->rendering_intent;
    return kInfoSrgb;
}

uint32 png_get_iCCP(png_struct_def* png_ptr, png_info_def* info_ptr,
                    char** name, int32* compression_type, uint8** profile,
                    uint32* proflen) { // 0x292050
    if (png_ptr == nullptr || info_ptr == nullptr || name == nullptr ||
        compression_type == nullptr || profile == nullptr ||
        proflen == nullptr || (info_ptr->valid & kInfoIccp) == 0)
        return 0;
    *name = info_ptr->iccp_name;
    *profile = info_ptr->iccp_profile;
    // TERAMATI r4: profile bytes 01 02 03 04 give proflen
    // 0x01020304, i.e. big-endian png_get_uint_32 decode, not a
    // raw little-endian load.  Dereferenced with no null check.
    const uint8* p = info_ptr->iccp_profile;
    *proflen = (static_cast<uint32>(p[0]) << 24) |
               (static_cast<uint32>(p[1]) << 16) |
               (static_cast<uint32>(p[2]) << 8) |
               static_cast<uint32>(p[3]);
    *compression_type = 0;
    return kInfoIccp;
}

int32 png_get_sPLT(png_struct_def* png_ptr, png_info_def* info_ptr,
                   png_sPLT_t** entries) { // 0x2920A4
    if (png_ptr == nullptr || info_ptr == nullptr || entries == nullptr)
        return 0;
    *entries = info_ptr->splt_palettes;
    return info_ptr->splt_palettes_num;
}

uint32 png_get_eXIf(png_struct_def* png_ptr, png_info_def* info_ptr,
                    uint8** exif) { // 0x2920C8
    (void)info_ptr;
    (void)exif;
    // String at 0x715D30 (TERAMATI).
    png_warning(png_ptr, "png_get_eXIf does not work; use png_get_eXIf_1");
    return 0;
}

uint32 png_get_eXIf_1(png_struct_def* png_ptr, png_info_def* info_ptr,
                      uint32* num_exif, uint8** exif) { // 0x2920E8
    // num_exif is dereferenced with no null check (TERAMATI).
    if (png_ptr == nullptr || info_ptr == nullptr || exif == nullptr ||
        (info_ptr->valid & kInfoExif) == 0)
        return 0;
    *num_exif = info_ptr->num_exif;
    *exif = info_ptr->exif;
    return kInfoExif;
}

uint32 png_get_hIST(png_struct_def* png_ptr, png_info_def* info_ptr,
                    uint16** hist) { // 0x292120
    if (png_ptr == nullptr || info_ptr == nullptr || hist == nullptr ||
        (info_ptr->valid & kInfoHist) == 0)
        return 0;
    *hist = info_ptr->hist;
    return kInfoHist;
}

uint32 png_get_IHDR(png_struct_def* png_ptr, png_info_def* info_ptr,
                    uint32* width, uint32* height, int32* bit_depth,
                    int32* color_type, int32* interlace_type,
                    int32* compression_type, int32* filter_type) { // 0x292150
    if (png_ptr == nullptr || info_ptr == nullptr)
        return 0;
    if (width != nullptr)
        *width = info_ptr->width;
    if (height != nullptr)
        *height = info_ptr->height;
    if (bit_depth != nullptr)
        *bit_depth = info_ptr->bit_depth;
    if (color_type != nullptr)
        *color_type = info_ptr->color_type;
    if (compression_type != nullptr)
        *compression_type = info_ptr->compression_type;
    if (filter_type != nullptr)
        *filter_type = info_ptr->filter_type;
    if (interlace_type != nullptr)
        *interlace_type = info_ptr->interlace_type;
    png_check_IHDR(png_ptr, info_ptr->width, info_ptr->height,
                   info_ptr->bit_depth, info_ptr->color_type,
                   info_ptr->interlace_type, info_ptr->compression_type,
                   info_ptr->filter_type);
    return 1; // PNG_INFO_IHDR
}

uint32 png_get_oFFs(png_struct_def* png_ptr, png_info_def* info_ptr,
                    int32* offset_x, int32* offset_y,
                    int32* unit_type) { // 0x2921E8
    if (png_ptr == nullptr || info_ptr == nullptr ||
        offset_x == nullptr || offset_y == nullptr ||
        unit_type == nullptr || (info_ptr->valid & kInfoOffs) == 0)
        return 0;
    *offset_x = info_ptr->x_offset;
    *offset_y = info_ptr->y_offset;
    *unit_type = info_ptr->offset_unit_type;
    return kInfoOffs;
}

uint32 png_get_pCAL(png_struct_def* png_ptr, png_info_def* info_ptr,
                    char** purpose, int32* X0, int32* X1, int32* type,
                    int32* nparams, char** units,
                    char*** params) { // 0x292230
    if (png_ptr == nullptr || info_ptr == nullptr || purpose == nullptr ||
        X0 == nullptr || X1 == nullptr || type == nullptr ||
        nparams == nullptr || units == nullptr || params == nullptr ||
        (info_ptr->valid & kInfoPcal) == 0)
        return 0;
    *purpose = info_ptr->pcal_purpose;
    *X0 = info_ptr->pcal_X0;
    *X1 = info_ptr->pcal_X1;
    *type = info_ptr->pcal_type;
    *nparams = info_ptr->pcal_nparams;
    *units = info_ptr->pcal_units;
    *params = info_ptr->pcal_params;
    return kInfoPcal;
}

uint32 png_get_sCAL_fixed(png_struct_def* png_ptr, png_info_def* info_ptr,
                          int32* unit, int32* width,
                          int32* height) { // 0x2922AC
    // Output pointers are not null-checked (TERAMATI).
    if (png_ptr == nullptr || info_ptr == nullptr ||
        (info_ptr->valid & kInfoScal) == 0)
        return 0;
    *unit = info_ptr->scal_unit;
    *width = png_fixed(png_ptr, std::atof(info_ptr->scal_width),
                       "sCAL width"); // string 0x7175D7
    *height = png_fixed(png_ptr, std::atof(info_ptr->scal_height),
                        "sCAL height"); // string 0x7175EA
    return kInfoScal;
}

uint32 png_get_sCAL(png_struct_def* png_ptr, png_info_def* info_ptr,
                    int32* unit, double* width, double* height) { // 0x29233C
    if (png_ptr == nullptr || info_ptr == nullptr ||
        (info_ptr->valid & kInfoScal) == 0)
        return 0;
    *unit = info_ptr->scal_unit;
    *width = std::atof(info_ptr->scal_width);
    *height = std::atof(info_ptr->scal_height);
    return kInfoScal;
}

uint32 png_get_sCAL_s(png_struct_def* png_ptr, png_info_def* info_ptr,
                      int32* unit, char** width, char** height) { // 0x2923AC
    if (png_ptr == nullptr || info_ptr == nullptr ||
        (info_ptr->valid & kInfoScal) == 0)
        return 0;
    *unit = info_ptr->scal_unit;
    *width = info_ptr->scal_width;
    *height = info_ptr->scal_height;
    return kInfoScal;
}

uint32 png_get_pHYs(png_struct_def* png_ptr, png_info_def* info_ptr,
                    uint32* res_x, uint32* res_y,
                    int32* unit_type) { // 0x2923EC
    return GetPhys(png_ptr, info_ptr, res_x, res_y, unit_type, false);
}

uint32 png_get_PLTE(png_struct_def* png_ptr, png_info_def* info_ptr,
                    png_color** palette, int32* num_palette) { // 0x29244C
    // num_palette is dereferenced with no null check (TERAMATI).
    if (png_ptr == nullptr || info_ptr == nullptr || palette == nullptr ||
        (info_ptr->valid & kInfoPlte) == 0)
        return 0;
    *palette = info_ptr->palette;
    *num_palette = info_ptr->num_palette;
    return kInfoPlte;
}

uint32 png_get_sBIT(png_struct_def* png_ptr, png_info_def* info_ptr,
                    png_color_8** sig_bit) { // 0x292484
    if (png_ptr == nullptr || info_ptr == nullptr || sig_bit == nullptr ||
        (info_ptr->valid & kInfoSbit) == 0)
        return 0;
    *sig_bit = &info_ptr->sig_bit;
    return kInfoSbit;
}

int32 png_get_text(png_struct_def* png_ptr, png_info_def* info_ptr,
                   png_text** text_ptr, int32* num_text) { // 0x2924B4
    if (png_ptr == nullptr || info_ptr == nullptr ||
        info_ptr->num_text < 1) {
        if (num_text != nullptr)
            *num_text = 0;
        return 0;
    }
    if (text_ptr != nullptr)
        *text_ptr = info_ptr->text;
    if (num_text != nullptr)
        *num_text = info_ptr->num_text;
    return info_ptr->num_text;
}

uint32 png_get_tIME(png_struct_def* png_ptr, png_info_def* info_ptr,
                    png_time** mod_time) { // 0x2924F8
    if (png_ptr == nullptr || info_ptr == nullptr ||
        mod_time == nullptr || (info_ptr->valid & kInfoTime) == 0)
        return 0;
    *mod_time = &info_ptr->mod_time;
    return kInfoTime;
}

uint32 png_get_tRNS(png_struct_def* png_ptr, png_info_def* info_ptr,
                    uint8** trans_alpha, int32* num_trans,
                    png_color_16** trans_color) { // 0x292528
    // Transcribed branch-for-branch (TERAMATI): the return value
    // is set only by the trans_alpha store (palette), the
    // trans_color store (non-palette) or the num_trans store.
    if (png_ptr == nullptr || info_ptr == nullptr ||
        (info_ptr->valid & kInfoTrns) == 0)
        return 0;
    uint32 ret = 0;
    if (info_ptr->color_type == 3) { // PNG_COLOR_TYPE_PALETTE
        if (trans_alpha != nullptr) {
            *trans_alpha = info_ptr->trans_alpha;
            ret = kInfoTrns;
        }
        if (trans_color != nullptr)
            *trans_color = &info_ptr->trans_color;
    } else {
        if (trans_color != nullptr) {
            *trans_color = &info_ptr->trans_color;
            ret = kInfoTrns;
        }
        if (trans_alpha != nullptr)
            *trans_alpha = nullptr;
    }
    if (num_trans != nullptr) {
        *num_trans = info_ptr->num_trans;
        ret = kInfoTrns;
    }
    return ret;
}

int32 png_get_unknown_chunks(png_struct_def* png_ptr,
                             png_info_def* info_ptr,
                             png_unknown_chunk** unknowns) { // 0x2925BC
    if (png_ptr == nullptr || info_ptr == nullptr || unknowns == nullptr)
        return 0;
    *unknowns = info_ptr->unknown_chunks;
    return info_ptr->unknown_chunks_num;
}

int32 png_get_rgb_to_gray_status(png_struct_def* png_ptr) { // 0x2925E0
    if (png_ptr == nullptr)
        return 0;
    return png_ptr->rgb_to_gray_status;
}

void* png_get_user_chunk_ptr(png_struct_def* png_ptr) { // 0x2925EC
    if (png_ptr == nullptr)
        return nullptr;
    return png_ptr->user_chunk_ptr;
}

std::size_t png_get_compression_buffer_size(
    png_struct_def* png_ptr) { // 0x2925F8
    if (png_ptr == nullptr)
        return 0;
    // Byte at +0x165 bit7 (mode bit15, INFERENSI) selects the
    // field: clear -> +0x1F0, set -> +0x4A0 (TERAMATI).
    return (png_ptr->mode_byte_165 & 0x80) != 0
               ? png_ptr->buffer_size_4A0
               : png_ptr->buffer_size_1F0;
}

uint32 png_get_user_width_max(png_struct_def* png_ptr) { // 0x292618
    if (png_ptr == nullptr)
        return 0;
    return png_ptr->user_width_max;
}

uint32 png_get_user_height_max(png_struct_def* png_ptr) { // 0x292624
    if (png_ptr == nullptr)
        return 0;
    return png_ptr->user_height_max;
}

uint32 png_get_chunk_cache_max(png_struct_def* png_ptr) { // 0x292630
    if (png_ptr == nullptr)
        return 0;
    return png_ptr->chunk_cache_max;
}

std::size_t png_get_chunk_malloc_max(png_struct_def* png_ptr) { // 0x29263C
    if (png_ptr == nullptr)
        return 0;
    return png_ptr->chunk_malloc_max;
}

uint32 png_get_io_state(png_struct_def* png_ptr) { // 0x292648
    return png_ptr->io_state; // no null check (TERAMATI)
}

uint32 png_get_io_chunk_type(png_struct_def* png_ptr) { // 0x292650
    return png_ptr->io_chunk_type; // no null check (TERAMATI)
}

int32 png_get_palette_max(png_struct_def* png_ptr,
                          png_info_def* info_ptr) { // 0x292658
    if (png_ptr == nullptr || info_ptr == nullptr)
        return -1;
    return png_ptr->palette_max;
}

} // extern "C"
