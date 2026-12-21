// L18_libpng implementasi. Lihat header untuk provenance/status.
// Label: TERAMATI = langsung dari disassembly/DWARF/string;
// INFERENSI = nama/arti konstanta dari konteks; shortcut ditandai.
#include "L18PngRead.h"

#include <cerrno>
#include <csetjmp>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace {

// mode bits (TERAMATI pemakaiannya)
constexpr png_uint_32 kModeIHDR = 0x0001;
constexpr png_uint_32 kModePLTE = 0x0002;
constexpr png_uint_32 kModeIDAT = 0x0004;
constexpr png_uint_32 kModeAfterIDAT = 0x0008;
constexpr png_uint_32 kModeIEND = 0x0010;
constexpr png_uint_32 kModeAfterIDAT2 = 0x2000;  // chunk sesudah IDAT
constexpr png_uint_32 kModeChunkHeader = 0x8000;
// flags bits (TERAMATI)
constexpr png_uint_32 kFlagBenignWarn = 0x100000;   // bit20
constexpr png_uint_32 kFlagAppWarnWarn = 0x200000;  // bit21
constexpr png_uint_32 kFlagAppErrorWarn = 0x400000; // bit22
constexpr png_uint_32 kFlagRowStarted = 0x40;       // flags bit6

constexpr png_uint_32 Chunk(char a, char b, char c, char d) {
    return (png_uint_32(png_byte(a)) << 24) | (png_uint_32(png_byte(b)) << 16) |
           (png_uint_32(png_byte(c)) << 8) | png_uint_32(png_byte(d));
}

void CopyTrunc(char* dst, png_size_t cap, png_const_charp src) {
    // Pola safecat(buffer, cap, 0, src) yang di-inline compiler.
    png_safecat(dst, cap, 0, src);
}

png_structp PngOf(png_image_display* display) {
    return display->image->opaque->png_ptr;
}
png_infop InfoOf(png_image_display* display) {
    return display->image->opaque->info_ptr;
}

// Adam7: (x_start, y_start, x_step, y_step) per pass. INFERENSI dari
// aritmetika pass di and_map/composite/background (ekuivalen).
constexpr int kAdam7[7][4] = {{0, 0, 8, 8}, {4, 0, 8, 8}, {0, 4, 4, 8},
                              {2, 0, 4, 4}, {0, 2, 2, 4}, {1, 0, 2, 2},
                              {0, 1, 1, 2}};

// Iterasi pass/row seperti loop asli: png_read_row sekali per row
// per pass, proses piksel pass itu. fn(y, x_start, x_step, count).
template <typename Fn>
int ReadPasses(png_image_display* display, Fn&& fn) {
    png_imagep image = display->image;
    png_structp png_ptr = PngOf(display);
    int passes = 1;
    if (png_ptr->interlaced == 1) passes = 7;
    else if (png_ptr->interlaced != 0)
        png_error(png_ptr, "unknown interlace type");
    for (int pass = 0; pass < passes; pass++) {
        int xs = 0, ys = 0, xstep = 1, ystep = 1;
        if (passes == 7) {
            xs = kAdam7[pass][0]; ys = kAdam7[pass][1];
            xstep = kAdam7[pass][2]; ystep = kAdam7[pass][3];
        }
        if (png_uint_32(xs) >= image->width && passes == 7) {
            // Tetap harus membaca row pass ini? Asli: row dilewati
            // bila tidak ada piksel (count==0 -> next pass).
            continue;
        }
        png_uint_32 count = (image->width - xs + xstep - 1) / xstep;
        for (png_uint_32 y = png_uint_32(ys); y < image->height; y += ystep) {
            png_read_row(png_ptr, display->row_buf, nullptr);
            fn(y, png_uint_32(xs), png_uint_32(xstep), count);
        }
    }
    return 1;
}

// Encode linear 16-bit -> sRGB 8-bit via tabel base/delta.
// Rumus TERAMATI di png_create_colormap_entry.
unsigned int EncodeSRGB(unsigned int linear) {
    unsigned int x = (linear << 8) - linear;  // linear*255
    unsigned int idx = x >> 15;
    unsigned int v = png_sRGB_base[idx] +
                     (((x & 0x7fff) * png_sRGB_delta[idx]) >> 12);
    return (v >> 8) & 0xff;
}

// Tentukan encoding dari gamma file (decode_gamma/create_entry).
// 1=sRGB, 3=gamma lain, 4=linear. gamma_threshold beda tipis antara
// kedua pemanggil di binary (100000 vs 99999) -- quirk TERAMATI.
int DetermineEncoding(png_image_display* display, png_fixed_point threshold) {
    png_structp png_ptr = PngOf(display);
    png_fixed_point gamma = png_ptr->colorspace.gamma;
    int encoding;
    if (!png_gamma_significant(gamma)) {
        encoding = 4;
    } else if (gamma > threshold ||
               (gamma != 0 &&
                png_gamma_significant(
                    png_fixed_point((std::int64_t(gamma) * 11 + 2) / 5)))) {
        // (gamma*11+2)/5: compiler memakai magic divide; INFERENSI
        // ini gamma*2.2 (uji apakah gamma file ~sRGB).
        encoding = 3;
        display->gamma = png_reciprocal(gamma);
    } else {
        encoding = 1;
    }
    display->encoding = encoding;
    return encoding;
}

}  // namespace

extern "C" {

// ================= pngerror.c =================

[[noreturn]] void png_error(png_const_structp png_ptr,
                            png_const_charp error_message) {
    if (png_ptr != nullptr && png_ptr->error_fn != nullptr)
        png_ptr->error_fn(const_cast<png_structp>(png_ptr), error_message);
    std::fprintf(stderr, "libpng error: %s",
                 error_message != nullptr ? error_message : "undefined");
    std::fputc('\n', stderr);
    png_longjmp(png_ptr, 1);
}

png_size_t png_safecat(png_charp buffer, png_size_t bufsize, png_size_t pos,
                       png_const_charp string) {
    if (buffer == nullptr || pos >= bufsize) return pos;
    if (string != nullptr) {
        while (pos + 1 < bufsize && *string != '\0')
            buffer[pos++] = *string++;
    }
    buffer[pos] = '\0';
    return pos;
}

png_charp png_format_number(png_charp start, png_charp end, int format,
                            long value) {
    // Format mundur dari end. format: 1=desimal, 2=desimal min 2 digit,
    // 3=hex, 4=hex min 2 digit, 5=fixed point (5 digit pecahan),
    // lain>5: desimal min 5 digit tanpa titik (TERAMATI).
    static const char kDigits[] = "0123456789ABCDEF";
    *--end = '\0';
    if (end <= start) return end;
    // Format di luar 1..5: value dibuang, hasil kosong (TERAMATI).
    if (format < 1 || format > 5) return end;
    unsigned long v = static_cast<unsigned long>(value);
    int count = 0;
    int min_digits = 1;
    int seen = 0;  // digit pecahan bukan-nol sudah ditulis (format 5)
    while (end > start) {
        if (v == 0 && count >= min_digits) break;
        switch (format) {
            case 1:
                *--end = kDigits[v % 10];
                v /= 10;
                break;
            case 2:
                min_digits = 2;
                *--end = kDigits[v % 10];
                v /= 10;
                break;
            case 3:
                *--end = kDigits[v & 0xf];
                v >>= 4;
                break;
            case 4:
                min_digits = 2;
                *--end = kDigits[v & 0xf];
                v >>= 4;
                break;
            default: {
                unsigned int digit = unsigned(v % 10);
                v /= 10;
                if (digit != 0 || seen) {
                    *--end = kDigits[digit];
                    seen = 1;
                }
                min_digits = 5;
                if (format == 5 && count == 4 && end > start) {
                    if (seen) {
                        *--end = '.';
                    } else {
                        seen = 0;
                        if (v == 0) *--end = '0';
                    }
                    min_digits = 5;
                }
                break;
            }
        }
        count++;
    }
    return end;
}

void png_warning(png_const_structp png_ptr, png_const_charp warning_message) {
    // Quirk TERAMATI: pesan diawali '#' -> lewati sampai spasi pertama
    // dalam 14 karakter pertama (offset = posisi spasi, maks 15);
    // tanpa spasi offset 15. Pesan lain offset 0.
    int offset = 0;
    if (png_ptr != nullptr && warning_message[0] == '#') {
        offset = 15;
        for (int i = 1; i <= 14; i++) {
            if (warning_message[i] == '\0') { offset = i; break; }
            if (warning_message[i] == ' ') {
                offset = i;
                break;
            }
        }
    }
    if (png_ptr != nullptr && png_ptr->warning_fn != nullptr) {
        png_ptr->warning_fn(const_cast<png_structp>(png_ptr),
                            warning_message + offset);
        return;
    }
    std::fprintf(stderr, "libpng warning: %s", warning_message + offset);
    std::fputc('\n', stderr);
}

void png_warning_parameter(char (*parameters)[32], int number,
                           png_const_charp string) {
    if (number < 1 || number > 8) return;
    char* dst = parameters[number - 1];
    if (dst == nullptr) return;
    CopyTrunc(dst, 32, string);
}

void png_warning_parameter_unsigned(char (*parameters)[32], int number,
                                    int format, unsigned long value) {
    char buffer[24];
    png_charp start = png_format_number(
        buffer, buffer + sizeof(buffer), format, long(value));
    png_warning_parameter(parameters, number, start);
}

void png_warning_parameter_signed(char (*parameters)[32], int number,
                                  int format, int value) {
    char buffer[24];
    unsigned long v = value < 0 ? 0UL - static_cast<unsigned long>(value)
                                : static_cast<unsigned long>(value);
    png_charp start = png_format_number(
        buffer, buffer + sizeof(buffer), format, long(v));
    if (value < 0 && start > buffer) *--start = '-';
    png_warning_parameter(parameters, number, start);
}

void png_formatted_warning(png_const_structp png_ptr,
                           char (*parameters)[32],
                           png_const_charp message) {
    char buffer[192];
    png_size_t pos = 0;
    // '@1'..'@8' diganti parameter; '@' lain disalin apa adanya.
    // (Shortcut: cabang '@9'/non-digit di binary menyalin karakter
    // sesudah '@' tanpa '@' -- BELUM TERBUKTI maksudnya, perilaku
    // upstream dipertahankan di sini.)
    while (*message != '\0' && pos < sizeof(buffer) - 1) {
        if (*message == '@' && parameters != nullptr &&
            message[1] >= '1' && message[1] <= '8') {
            pos = png_safecat(buffer, sizeof(buffer), pos,
                              parameters[message[1] - '1']);
            message += 2;
        } else {
            buffer[pos++] = *message++;
        }
    }
    buffer[pos] = '\0';
    png_warning(png_ptr, buffer);
}

void png_format_buffer(png_const_structp png_ptr, png_charp buffer,
                       png_const_charp message) {
    static const char kHex[] = "0123456789ABCDEF";
    png_size_t pos = 0;
    for (int shift = 24; shift >= 0; shift -= 8) {
        png_byte c = png_byte(png_ptr->chunk_name >> shift);
        if (c >= 'A' && c <= 'z' && !(c > 'Z' && c < 'a')) {
            buffer[pos++] = char(c);
        } else {
            buffer[pos++] = '[';
            buffer[pos++] = kHex[c >> 4];
            buffer[pos++] = kHex[c & 0xf];
            buffer[pos++] = ']';
        }
    }
    buffer[pos] = '\0';
    // Buffer pemanggil 200 byte (TERAMATI dari batas safecat inline).
    pos = png_safecat(buffer, 200, pos, ": ");
    png_safecat(buffer, 200, pos, message);
}

void png_benign_error(png_const_structp png_ptr, png_const_charp message) {
    bool in_chunk = (png_ptr->mode & kModeChunkHeader) != 0 &&
                    png_ptr->chunk_name != 0;
    if ((png_ptr->flags & kFlagBenignWarn) != 0) {
        if (in_chunk) {
            char buffer[200];
            png_format_buffer(png_ptr, buffer, message);
            png_warning(png_ptr, buffer);
        } else {
            png_warning(png_ptr, message);
        }
    } else if (in_chunk) {
        png_chunk_error(png_ptr, message);
    } else {
        png_error(png_ptr, message);
    }
}

void png_chunk_warning(png_const_structp png_ptr, png_const_charp message) {
    if (png_ptr != nullptr) {
        char buffer[200];
        png_format_buffer(png_ptr, buffer, message);
        png_warning(png_ptr, buffer);
    } else {
        png_warning(png_ptr, message);
    }
}

[[noreturn]] void png_chunk_error(png_const_structp png_ptr,
                                  png_const_charp message) {
    if (png_ptr == nullptr) png_error(png_ptr, message);
    char buffer[200];
    png_format_buffer(png_ptr, buffer, message);
    png_error(png_ptr, buffer);
}

void png_app_warning(png_const_structp png_ptr, png_const_charp message) {
    if ((png_ptr->flags & kFlagAppWarnWarn) != 0)
        png_warning(png_ptr, message);
    else
        png_error(png_ptr, message);
}

void png_app_error(png_const_structp png_ptr, png_const_charp message) {
    if ((png_ptr->flags & kFlagAppErrorWarn) != 0)
        png_warning(png_ptr, message);
    else
        png_error(png_ptr, message);
}

void png_chunk_benign_error(png_const_structp png_ptr,
                            png_const_charp message) {
    if ((png_ptr->flags & kFlagBenignWarn) != 0) {
        char buffer[200];
        png_format_buffer(png_ptr, buffer, message);
        png_warning(png_ptr, buffer);
    } else {
        png_chunk_error(png_ptr, message);
    }
}

void png_chunk_report(png_const_structp png_ptr, png_const_charp message,
                      int error) {
    if ((png_ptr->mode & kModeChunkHeader) != 0) {
        if (error > 1 && (png_ptr->flags & kFlagBenignWarn) == 0) {
            png_chunk_error(png_ptr, message);
        } else {
            char buffer[200];
            png_format_buffer(png_ptr, buffer, message);
            png_warning(png_ptr, buffer);
        }
    } else if (error > 0) {
        if ((png_ptr->flags & kFlagAppErrorWarn) != 0)
            png_warning(png_ptr, message);
        else
            png_error(png_ptr, message);
    } else {
        if ((png_ptr->flags & kFlagAppWarnWarn) != 0)
            png_warning(png_ptr, message);
        else
            png_error(png_ptr, message);
    }
}

[[noreturn]] void png_fixed_error(png_const_structp png_ptr,
                                  png_const_charp message) {
    char buffer[200];
    png_size_t pos = png_safecat(buffer, sizeof(buffer), 0,
                                 "fixed point overflow in ");
    png_safecat(buffer, sizeof(buffer), pos, message);
    png_error(png_ptr, buffer);
}

void* png_set_longjmp_fn(png_structp png_ptr, png_longjmp_ptr longjmp_fn,
                         png_size_t jmp_buf_size) {
    if (png_ptr == nullptr) return nullptr;
    if (png_ptr->jmp_buf_ptr != nullptr) {
        if (png_ptr->jmp_buf_size != 0) {
            if (png_ptr->jmp_buf_size == jmp_buf_size) {
                png_ptr->longjmp_fn = longjmp_fn;
                return png_ptr->jmp_buf_ptr;
            }
            png_warning(png_ptr, "Application jmp_buf size changed");
            return nullptr;
        }
        if (png_ptr->jmp_buf_ptr != png_ptr)
            png_error(png_ptr, "Libpng jmp_buf still allocated");
        if (sizeof(png_ptr->jmp_buf_local) == jmp_buf_size) {
            png_ptr->longjmp_fn = longjmp_fn;
            return png_ptr->jmp_buf_ptr;
        }
        png_warning(png_ptr, "Application jmp_buf size changed");
        return nullptr;
    }
    png_ptr->jmp_buf_size = 0;
    if (jmp_buf_size > sizeof(png_ptr->jmp_buf_local)) {
        png_ptr->jmp_buf_ptr = png_malloc_warn(png_ptr, jmp_buf_size);
        if (png_ptr->jmp_buf_ptr == nullptr) return nullptr;
        png_ptr->jmp_buf_size = jmp_buf_size;
    } else {
        png_ptr->jmp_buf_ptr = png_ptr;  // jmp_buf_local di awal struct
    }
    png_ptr->longjmp_fn = longjmp_fn;
    return png_ptr->jmp_buf_ptr;
}

void png_free_jmpbuf(png_structp png_ptr) {
    if (png_ptr == nullptr) return;
    void* jmp_buf_ptr = png_ptr->jmp_buf_ptr;
    if (jmp_buf_ptr != nullptr && jmp_buf_ptr != png_ptr &&
        png_ptr->jmp_buf_size != 0) {
        // Pasang jmp_buf lokal dulu agar error saat free tidak lompat
        // ke buffer yang sedang dibebaskan (TERAMATI setjmp di sini).
        std::jmp_buf local;
        if (setjmp(local) == 0) {
            png_ptr->longjmp_fn =
                reinterpret_cast<png_longjmp_ptr>(&std::longjmp);
            png_ptr->jmp_buf_ptr = &local;
            png_ptr->jmp_buf_size = 0;
            png_free(png_ptr, jmp_buf_ptr);
        }
    }
    png_ptr->jmp_buf_ptr = nullptr;
    png_ptr->jmp_buf_size = 0;
    png_ptr->longjmp_fn = nullptr;
}

[[noreturn]] void png_longjmp(png_const_structp png_ptr, int value) {
    if (png_ptr != nullptr && png_ptr->longjmp_fn != nullptr &&
        png_ptr->jmp_buf_ptr != nullptr)
        png_ptr->longjmp_fn(png_ptr->jmp_buf_ptr, value);
    std::abort();
}

void png_set_error_fn(png_structp png_ptr, png_voidp error_ptr,
                      png_error_ptr error_fn, png_error_ptr warning_fn) {
    if (png_ptr == nullptr) return;
    png_ptr->error_ptr = error_ptr;
    png_ptr->error_fn = error_fn;
    png_ptr->warning_fn = warning_fn;
}

png_voidp png_get_error_ptr(png_const_structp png_ptr) {
    if (png_ptr == nullptr) return nullptr;
    return png_ptr->error_ptr;
}

[[noreturn]] void png_safe_error(png_structp png_ptr,
                                 png_const_charp message) {
    png_imagep image = static_cast<png_imagep>(png_ptr->error_ptr);
    if (image == nullptr) std::abort();
    CopyTrunc(image->message, sizeof(image->message), message);
    image->warning_or_error |= 2;
    if (image->opaque != nullptr && image->opaque->error_buf != nullptr)
        std::longjmp(*static_cast<std::jmp_buf*>(image->opaque->error_buf), 1);
    // Tidak ada tujuan longjmp: prefix pesan lalu abort (TERAMATI).
    char buffer[64];
    png_size_t pos = png_safecat(buffer, sizeof(buffer), 0, "bad longjmp: ");
    png_safecat(buffer, sizeof(buffer), pos, message);
    CopyTrunc(image->message, sizeof(image->message), buffer);
    std::abort();
}

void png_safe_warning(png_structp png_ptr, png_const_charp message) {
    png_imagep image = static_cast<png_imagep>(png_ptr->error_ptr);
    if (image->warning_or_error != 0) return;
    CopyTrunc(image->message, sizeof(image->message), message);
    image->warning_or_error |= 1;
}

int png_safe_execute(png_imagep image, int (*function)(png_voidp),
                     png_voidp arg) {
    // TERAMATI disasm orig 0x291508: jmp_buf is stack-local
    // (sp+8, frame 0x150), no malloc. The previous error_buf
    // is saved and restored (nested calls re-arm with the new
    // buffer, not a direct-call bypass); on a zero result
    // png_image_free runs after the restore, so it only acts
    // when the restored error_buf is null. The former rev
    // heap-allocated the jmp_buf (malloc 256 on arm64) to
    // survive png_image_free_function freeing error_buf;
    // that function actually png_free()s the png_control
    // itself (orig 0x290028), fixed in L12Png.cpp. The heap
    // allocation was the first claim-log divergence in
    // case_batch3_png (rev malloc(256) vs orig malloc(90)
    // keep-unknown list).
    std::jmp_buf buffer;
    png_voidp saved_error_buf = image->opaque->error_buf;
    volatile int result;
    if (setjmp(buffer) == 0) {
        image->opaque->error_buf = &buffer;
        result = function(arg);
    } else {
        result = 0;
    }
    image->opaque->error_buf = saved_error_buf;
    if (result == 0)
        png_image_free(image);
    return result;
}

// ================= pngread.c: struktur dasar =================

}  // extern "C"
namespace {
png_structp CreateReadStruct(png_const_charp user_png_ver, png_voidp error_ptr,
                             png_error_ptr error_fn, png_error_ptr warning_fn,
                             png_voidp mem_ptr, png_malloc_ptr malloc_fn,
                             png_free_ptr free_fn) {
    png_structp png_ptr = png_create_png_struct(
        user_png_ver, error_ptr, error_fn, warning_fn, mem_ptr, malloc_fn,
        free_fn);
    if (png_ptr != nullptr) {
        png_uint_32 flags = png_ptr->flags;
        png_ptr->mode = kModeChunkHeader;
        png_ptr->IDAT_read_size = 0x2000;
        png_ptr->flags = flags | kFlagBenignWarn | kFlagAppWarnWarn;
        png_set_read_fn(png_ptr, nullptr, nullptr);
    }
    return png_ptr;
}

using ChunkHandler = void (*)(png_structp, png_infop, png_uint_32);
ChunkHandler KnownChunk(png_uint_32 name) {
    switch (name) {
        case Chunk('I','H','D','R'): return png_handle_IHDR;
        case Chunk('P','L','T','E'): return png_handle_PLTE;
        case Chunk('I','E','N','D'): return png_handle_IEND;
        case Chunk('g','A','M','A'): return png_handle_gAMA;
        case Chunk('s','B','I','T'): return png_handle_sBIT;
        case Chunk('c','H','R','M'): return png_handle_cHRM;
        case Chunk('s','R','G','B'): return png_handle_sRGB;
        case Chunk('i','C','C','P'): return png_handle_iCCP;
        case Chunk('t','R','N','S'): return png_handle_tRNS;
        case Chunk('b','K','G','D'): return png_handle_bKGD;
        case Chunk('h','I','S','T'): return png_handle_hIST;
        case Chunk('e','X','I','f'): return png_handle_eXIf;
        case Chunk('p','H','Y','s'): return png_handle_pHYs;
        case Chunk('o','F','F','s'): return png_handle_oFFs;
        case Chunk('p','C','A','L'): return png_handle_pCAL;
        case Chunk('s','C','A','L'): return png_handle_sCAL;
        case Chunk('t','I','M','E'): return png_handle_tIME;
        case Chunk('t','E','X','t'): return png_handle_tEXt;
        case Chunk('z','T','X','t'): return png_handle_zTXt;
        case Chunk('i','T','X','t'): return png_handle_iTXt;
        case Chunk('s','P','L','T'): return png_handle_sPLT;
        default: return nullptr;
    }
}
}  // namespace
extern "C" {

png_structp png_create_read_struct(png_const_charp user_png_ver,
                                   png_voidp error_ptr,
                                   png_error_ptr error_fn,
                                   png_error_ptr warning_fn) {
    return CreateReadStruct(user_png_ver, error_ptr, error_fn, warning_fn,
                            nullptr, nullptr, nullptr);
}

png_structp png_create_read_struct_2(png_const_charp user_png_ver,
                                     png_voidp error_ptr,
                                     png_error_ptr error_fn,
                                     png_error_ptr warning_fn,
                                     png_voidp mem_ptr,
                                     png_malloc_ptr malloc_fn,
                                     png_free_ptr free_fn) {
    return CreateReadStruct(user_png_ver, error_ptr, error_fn, warning_fn,
                            mem_ptr, malloc_fn, free_fn);
}

void png_read_info(png_structp png_ptr, png_infop info_ptr) {
    if (png_ptr == nullptr || info_ptr == nullptr) return;
    png_read_sig(png_ptr, info_ptr);
    for (;;) {
        png_uint_32 length = png_read_chunk_header(png_ptr);
        png_uint_32 name = png_ptr->chunk_name;
        if (name == Chunk('I','D','A','T')) {
            if ((png_ptr->mode & kModeIHDR) == 0)
                png_chunk_error(png_ptr, "Missing IHDR before IDAT");
            if ((png_ptr->mode & kModePLTE) == 0 &&
                png_ptr->color_type == 3)
                png_chunk_error(png_ptr, "Missing PLTE before IDAT");
            if ((png_ptr->mode & kModeAfterIDAT) != 0)
                png_chunk_benign_error(png_ptr, "Too many IDATs found");
            png_ptr->mode |= kModeIDAT;
        } else if ((png_ptr->mode & kModeIDAT) != 0) {
            png_ptr->mode |= kModeAfterIDAT2 | kModeAfterIDAT;
        }
        if (name == Chunk('I','E','N','D')) {
            png_handle_IEND(png_ptr, info_ptr, length);
            continue;
        }
        if (name == Chunk('I','H','D','R')) {
            png_handle_IHDR(png_ptr, info_ptr, length);
            continue;
        }
        int handling = png_chunk_unknown_handling(png_ptr, name);
        if (handling != 0) {
            png_handle_unknown(png_ptr, info_ptr, length, handling);
            if (name == Chunk('P','L','T','E')) png_ptr->mode |= kModePLTE;
            if (name == Chunk('I','D','A','T')) {
                png_ptr->idat_size = 0;  // quirk TERAMATI
                return;
            }
            continue;
        }
        if (name == Chunk('P','L','T','E')) {
            png_handle_PLTE(png_ptr, info_ptr, length);
            continue;
        }
        if (name == Chunk('I','D','A','T')) {
            png_ptr->idat_size = length;
            return;
        }
        if (ChunkHandler handler = KnownChunk(name))
            handler(png_ptr, info_ptr, length);
        else
            png_handle_unknown(png_ptr, info_ptr, length, 0);
    }
}

void png_read_update_info(png_structp png_ptr, png_infop info_ptr) {
    if (png_ptr == nullptr) return;
    if ((png_ptr->flags & kFlagRowStarted) != 0)
        png_app_error(png_ptr,
                      "png_read_update_info/png_start_read_image: "
                      "duplicate call");
    else {
        png_read_start_row(png_ptr);
        png_read_transform_info(png_ptr, info_ptr);
    }
}

void png_start_read_image(png_structp png_ptr) {
    if (png_ptr == nullptr) return;
    if ((png_ptr->flags & kFlagRowStarted) != 0)
        png_app_error(png_ptr,
                      "png_start_read_image/png_read_update_info: "
                      "duplicate call");
    else
        png_read_start_row(png_ptr);
}

void png_read_row(png_structp png_ptr, png_bytep row, png_bytep display_row) {
    if (png_ptr == nullptr) return;
    if ((png_ptr->flags & kFlagRowStarted) == 0) png_read_start_row(png_ptr);

    png_row_info row_info{};
    row_info.width = png_ptr->iwidth;
    row_info.color_type = png_ptr->color_type;
    row_info.bit_depth = png_ptr->bit_depth;
    row_info.channels = png_ptr->channels;
    row_info.pixel_depth = png_ptr->pixel_depth;
    if (row_info.pixel_depth >= 8)
        row_info.rowbytes = png_size_t(row_info.pixel_depth / 8) *
                            row_info.width;
    else
        row_info.rowbytes =
            (png_size_t(row_info.width) * row_info.pixel_depth + 7) / 8;

    // Interlace tanpa transformasi interlace: row yang tidak ada di
    // pass ini hanya di-combine ke display_row (TERAMATI tabel pass).
    if (png_ptr->interlaced != 0 &&
        (png_ptr->transformations & 0x2) != 0) {
        png_uint_32 y = png_ptr->row_number;
        bool read = false, combine = false;
        switch (png_ptr->pass) {
            case 0: read = (y & 7) == 0; combine = !read; break;
            case 1:
                read = (y & 7) == 0 && png_ptr->width > 4;
                combine = !read;
                break;
            case 2:
                read = (y & 7) == 4;
                combine = !read && display_row != nullptr && (y & 4) != 0;
                break;
            case 3:
                read = (y & 3) == 0 && png_ptr->width > 2;
                combine = !read;
                break;
            case 4:
                read = (y & 3) == 2;
                combine = !read && display_row != nullptr && (y & 2) != 0;
                break;
            case 5:
                read = (y & 1) == 0 && png_ptr->width > 1;
                combine = !read;
                break;
            default: read = (y & 1) != 0; break;
        }
        if (!read) {
            if (combine && display_row != nullptr)
                png_combine_row(png_ptr, display_row, 1);
            png_read_finish_row(png_ptr);
            return;
        }
    }

    if ((png_ptr->mode & kModeIDAT) == 0)
        png_error(png_ptr, "Invalid attempt to read row data");

    png_ptr->row_buf[0] = 0xff;
    png_read_IDAT_data(png_ptr, png_ptr->row_buf, row_info.rowbytes + 1);
    png_byte filter = png_ptr->row_buf[0];
    if (filter != 0) {
        if (filter > 4) png_error(png_ptr, "bad adaptive filter value");
        // Batch58: argumen kelima filter WAJIB diteruskan.
        // Deklarasi lama 4-arg menempel ke definisi extern "C"
        // 5-arg L14 (simbol sama), jadi filter terbaca sampah
        // register. TERAMATI disasm png_read_filter_row
        // 0x2a1f78 sub w8,w4,#1 + batch57 png colormapped 0
        // (filter Sub/Up dari byte filter fixture) buffer
        // hash beda, colormap/processing/rowStep sama.
        png_read_filter_row(png_ptr, &row_info, png_ptr->row_buf + 1,
                            png_ptr->prev_row + 1, filter);
    }
    std::memcpy(png_ptr->prev_row, png_ptr->row_buf, row_info.rowbytes + 1);

    // MNG intrapixel differencing (filter_type 64), TERAMATI:
    // hanya RGB/RGBA 8/16-bit, akumulasi antar kanal.
    if ((png_ptr->mng_features_permitted & 0x4) != 0 &&
        png_ptr->filter_type == 64 && (row_info.color_type & 2) != 0) {
        png_bytep rp = png_ptr->row_buf + 1;
        if (row_info.bit_depth == 8 &&
            (row_info.color_type == 2 || row_info.color_type == 6)) {
            int stride = row_info.color_type == 2 ? 3 : 4;
            for (png_uint_32 i = 0; i < row_info.width; i++, rp += stride) {
                // TERAMATI: R += G lama; B += G lama.
                png_byte g = rp[1];
                rp[0] = png_byte(rp[0] + g);
                rp[2] = png_byte(rp[2] + g);
            }
        } else if (row_info.bit_depth == 16 &&
                   (row_info.color_type == 2 || row_info.color_type == 6)) {
            int stride = row_info.color_type == 2 ? 6 : 8;
            for (png_uint_32 i = 0; i < row_info.width; i++, rp += stride) {
                auto get16 = [](png_bytep p) {
                    return unsigned((p[0] << 8) | p[1]);
                };
                auto put16 = [](png_bytep p, unsigned v) {
                    p[0] = png_byte(v >> 8);
                    p[1] = png_byte(v);
                };
                unsigned r = get16(rp), g = get16(rp + 2), b = get16(rp + 4);
                // TERAMATI: R += G lama; B += G lama (big-endian).
                put16(rp, r + g);
                put16(rp + 4, b + g);
            }
        }
    }

    if (png_ptr->transformations != 0)
        png_do_read_transformations(png_ptr, &row_info);

    if (png_ptr->transformed_pixel_depth != 0) {
        if (png_ptr->transformed_pixel_depth != row_info.pixel_depth)
            png_error(png_ptr,
                      "internal sequential row size calculation error");
    } else {
        png_ptr->transformed_pixel_depth = row_info.pixel_depth;
        if (row_info.pixel_depth > png_ptr->maximum_pixel_depth)
            png_error(png_ptr, "sequential row overflow");
    }

    if (png_ptr->interlaced != 0 &&
        (png_ptr->transformations & 0x2) != 0) {
        if (png_ptr->pass <= 5)
            png_do_read_interlace(&row_info, png_ptr->row_buf + 1,
                                  png_ptr->pass);
        if (display_row != nullptr)
            png_combine_row(png_ptr, display_row, 1);
        if (row != nullptr) png_combine_row(png_ptr, row, 0);
    } else {
        if (row != nullptr) png_combine_row(png_ptr, row, -1);
        if (display_row != nullptr)
            png_combine_row(png_ptr, display_row, -1);
    }

    png_read_finish_row(png_ptr);
    if (png_ptr->read_row_fn != nullptr)
        png_ptr->read_row_fn(png_ptr, png_ptr->row_number, png_ptr->pass);
}

void png_read_rows(png_structp png_ptr, png_byte** row,
                   png_byte** display_row, png_uint_32 num_rows) {
    if (png_ptr == nullptr) return;
    for (png_uint_32 i = 0; i < num_rows; i++) {
        png_bytep r = row != nullptr ? row[i] : nullptr;
        png_bytep d = display_row != nullptr ? display_row[i] : nullptr;
        if (row == nullptr && display_row == nullptr) break;
        png_read_row(png_ptr, r, d);
    }
}

void png_read_image(png_structp png_ptr, png_byte** image) {
    if (png_ptr == nullptr) return;
    int passes;
    if ((png_ptr->flags & kFlagRowStarted) == 0) {
        passes = png_set_interlace_handling(png_ptr);
        if ((png_ptr->flags & kFlagRowStarted) != 0)
            png_app_error(png_ptr,
                          "png_start_read_image/png_read_update_info: "
                          "duplicate call");
        else
            png_read_start_row(png_ptr);
    } else {
        if (png_ptr->interlaced != 0 &&
            (png_ptr->transformations & 0x2) == 0) {
            png_warning(png_ptr,
                        "Interlace handling should be turned on when "
                        "using png_read_image");
            png_ptr->num_rows = png_ptr->height;
        }
        passes = png_set_interlace_handling(png_ptr);
    }
    for (int pass = 0; pass < passes; pass++)
        for (png_uint_32 y = 0; y < png_ptr->height; y++)
            png_read_row(png_ptr, image[y], nullptr);
}

void png_read_end(png_structp png_ptr, png_infop info_ptr) {
    if (png_ptr == nullptr) return;
    if (png_chunk_unknown_handling(png_ptr, Chunk('I','D','A','T')) == 0)
        png_read_finish_IDAT(png_ptr);
    if (png_ptr->color_type == 3 &&
        png_ptr->num_palette_max > png_ptr->num_palette)
        png_benign_error(png_ptr,
                         "Read palette index exceeding num_palette");
    for (;;) {
        png_uint_32 length = png_read_chunk_header(png_ptr);
        png_uint_32 name = png_ptr->chunk_name;
        bool is_idat = name == Chunk('I','D','A','T');
        if (!is_idat) png_ptr->mode |= kModeAfterIDAT2;
        if (name == Chunk('I','H','D','R')) {
            png_handle_IHDR(png_ptr, info_ptr, length);
        } else if (name == Chunk('I','E','N','D')) {
            png_handle_IEND(png_ptr, info_ptr, length);
        } else if (info_ptr == nullptr) {
            png_crc_finish(png_ptr, length);
        } else {
            int handling = png_chunk_unknown_handling(png_ptr, name);
            if (handling != 0) {
                if (is_idat) {
                    // Quirk TERAMATI: string diawali '.' di cabang ini.
                    bool benign = true;
                    if ((length == 0 || (png_ptr->flags & 0x8) != 0) &&
                        (png_ptr->mode & kModeAfterIDAT2) == 0)
                        benign = false;
                    if (benign)
                        png_benign_error(png_ptr, ".Too many IDATs found");
                }
                png_handle_unknown(png_ptr, info_ptr, length, handling);
                if (name == Chunk('P','L','T','E'))
                    png_ptr->mode |= kModePLTE;
            } else if (is_idat) {
                bool benign = true;
                if ((length == 0 || (png_ptr->flags & 0x8) != 0) &&
                    (png_ptr->mode & kModeAfterIDAT2) == 0)
                    benign = false;
                // Quirk TERAMATI: string diawali ".." di cabang ini.
                if (benign)
                    png_benign_error(png_ptr, "..Too many IDATs found");
                png_crc_finish(png_ptr, length);
            } else if (ChunkHandler handler = KnownChunk(name)) {
                handler(png_ptr, info_ptr, length);
                if (name == Chunk('P','L','T','E'))
                    png_ptr->mode |= kModePLTE;
            } else {
                png_handle_unknown(png_ptr, info_ptr, length, 0);
            }
        }
        if ((png_ptr->mode & kModeIEND) != 0) return;
    }
}

void png_destroy_read_struct(png_structp* png_ptr_ptr, png_infop* info_ptr_ptr,
                             png_infop* end_info_ptr_ptr) {
    if (png_ptr_ptr == nullptr) return;
    png_structp png_ptr = *png_ptr_ptr;
    if (png_ptr == nullptr) return;
    png_destroy_info_struct(png_ptr, end_info_ptr_ptr);
    png_destroy_info_struct(png_ptr, info_ptr_ptr);
    *png_ptr_ptr = nullptr;
    png_destroy_gamma_table(png_ptr);
    auto free_field = [&](png_bytep& field) {
        png_free(png_ptr, field);
        field = nullptr;
    };
    free_field(png_ptr->big_row_buf);
    free_field(png_ptr->big_prev_row);
    free_field(png_ptr->read_buffer);
    // palette_lookup (+0x3b0) & quantize_index (+0x3b8): field tidak
    // dinamai di header, akses via offset TERAMATI.
    auto* base = reinterpret_cast<char*>(png_ptr);
    auto free_at = [&](std::size_t off) {
        png_bytep& field = *reinterpret_cast<png_bytep*>(base + off);
        png_free(png_ptr, field);
        field = nullptr;
    };
    free_at(0x3b0);
    free_at(0x3b8);
    if ((png_ptr->free_me & 0x1000) != 0) {
        png_zfree(png_ptr, png_ptr->palette);
        png_ptr->palette = nullptr;
    }
    png_ptr->free_me &= ~0x1000u;
    if ((png_ptr->free_me & 0x2000) != 0) {
        png_free(png_ptr, png_ptr->trans_alpha);
        png_ptr->trans_alpha = nullptr;
    }
    png_ptr->free_me &= ~0x2000u;
    // zstream di +0x178 (DWARF)
    inflateEnd(base + 0x178);
    free_field(png_ptr->save_buffer);
    free_at(0x470);  // unknown_chunk.data
    free_at(0x400);  // chunk_list
    png_destroy_png_struct(png_ptr);
}

void png_set_read_status_fn(png_structp png_ptr,
                            png_read_status_ptr read_row_fn) {
    if (png_ptr != nullptr) png_ptr->read_row_fn = read_row_fn;
}

void png_read_png(png_structp png_ptr, png_infop info_ptr, int transforms,
                  png_voidp params) {
    (void)params;
    if (png_ptr == nullptr || info_ptr == nullptr) return;
    png_read_info(png_ptr, info_ptr);
    if ((info_ptr->height >> 29) != 0)
        png_error(png_ptr, "Image is too high to process with png_read_png()");
    if ((transforms & 0x8000) != 0) png_set_scale_16(png_ptr);
    if ((transforms & 0x0001) != 0) png_set_strip_16(png_ptr);
    if ((transforms & 0x0002) != 0) png_set_strip_alpha(png_ptr);
    if ((transforms & 0x0004) != 0) png_set_packing(png_ptr);
    if ((transforms & 0x0008) != 0) png_set_packswap(png_ptr);
    if ((transforms & 0x0010) != 0) png_set_expand(png_ptr);
    if ((transforms & 0x0020) != 0) png_set_invert_mono(png_ptr);
    if ((transforms & 0x0040) != 0 && (info_ptr->valid & 0x2) != 0)
        png_set_shift(png_ptr, &info_ptr->sig_bit);
    if ((transforms & 0x0080) != 0) png_set_bgr(png_ptr);
    if ((transforms & 0x0100) != 0) png_set_swap_alpha(png_ptr);
    if ((transforms & 0x0200) != 0) png_set_swap(png_ptr);
    if ((transforms & 0x0400) != 0) png_set_invert_alpha(png_ptr);
    if ((transforms & 0x2000) != 0) png_set_gray_to_rgb(png_ptr);
    if ((transforms & 0x4000) != 0) png_set_expand_16(png_ptr);
    png_set_interlace_handling(png_ptr);
    if ((png_ptr->flags & kFlagRowStarted) != 0)
        png_app_error(png_ptr,
                      "png_read_update_info/png_start_read_image: "
                      "duplicate call");
    else {
        png_read_start_row(png_ptr);
        png_read_transform_info(png_ptr, info_ptr);
    }
    png_free_data(png_ptr, info_ptr, 0x40, 0);
    if (info_ptr->row_pointers == nullptr) {
        info_ptr->row_pointers = static_cast<png_byte**>(
            png_malloc(png_ptr, info_ptr->height * sizeof(png_byte*)));
        for (png_uint_32 y = 0; y < info_ptr->height; y++)
            info_ptr->row_pointers[y] = nullptr;
        info_ptr->free_me |= 0x40;
        for (png_uint_32 y = 0; y < info_ptr->height; y++)
            info_ptr->row_pointers[y] = static_cast<png_bytep>(
                png_malloc(png_ptr, info_ptr->rowbytes));
    }
    png_read_image(png_ptr, info_ptr->row_pointers);
    info_ptr->valid |= 0x8000;
    png_read_end(png_ptr, info_ptr);
}

// ================= simplified API =================

int png_image_read_init(png_imagep image) {
    if (image->opaque != nullptr)
        return png_image_error(image, "png_image_read: opaque pointer not NULL");
    png_structp png_ptr = png_create_png_struct(
        "1.6.34", image, png_safe_error, png_safe_warning, nullptr, nullptr,
        nullptr);
    png_infop info_ptr = nullptr;
    png_control* control = nullptr;
    if (png_ptr != nullptr) {
        png_ptr->mode = kModeChunkHeader;
        png_ptr->IDAT_read_size = 0x2000;
        png_ptr->flags |= kFlagBenignWarn | kFlagAppWarnWarn;
        png_set_read_fn(png_ptr, nullptr, nullptr);
        std::memset(image, 0, sizeof(*image));
        image->version = 1;
        info_ptr = png_create_info_struct(png_ptr);
        if (info_ptr != nullptr) {
            control = static_cast<png_control*>(
                png_malloc_warn(png_ptr, sizeof(png_control)));
            if (control != nullptr) {
                std::memset(control, 0, sizeof(*control));
                control->png_ptr = png_ptr;
                control->info_ptr = info_ptr;
                image->opaque = control;
                return 1;
            }
        }
    } else {
        std::memset(image, 0, sizeof(*image));
        image->version = 1;
    }
    if (png_ptr != nullptr) {
        if (info_ptr != nullptr) png_destroy_info_struct(png_ptr, &info_ptr);
        png_destroy_read_struct(&png_ptr, nullptr, nullptr);
    }
    return png_image_error(image, "png_image_read: out of memory");
}

}  // extern "C"
namespace {
int BeginCheck(png_imagep image, png_const_charp version_msg,
               png_const_charp invalid_msg, bool arg_ok) {
    if (image == nullptr) return 0;
    if (image->version != 1) return png_image_error(image, version_msg);
    if (!arg_ok) return png_image_error(image, invalid_msg);
    return -1;  // lanjut
}
}  // namespace
extern "C" {

int png_image_begin_read_from_stdio(png_imagep image, std::FILE* file) {
    int check = BeginCheck(
        image, "png_image_begin_read_from_stdio: incorrect PNG_IMAGE_VERSION",
        "png_image_begin_read_from_stdio: invalid argument", file != nullptr);
    if (check >= 0) return check;
    if (png_image_read_init(image) == 0) return 0;
    image->opaque->png_ptr->io_ptr = file;
    return png_safe_execute(image, png_image_read_header, image);
}

int png_image_begin_read_from_file(png_imagep image,
                                   png_const_charp file_name) {
    int check = BeginCheck(
        image, "png_image_begin_read_from_file: incorrect PNG_IMAGE_VERSION",
        "png_image_begin_read_from_file: invalid argument",
        file_name != nullptr);
    if (check >= 0) return check;
    std::FILE* file = std::fopen(file_name, "rb");
    if (file == nullptr)
        return png_image_error(image, std::strerror(errno));
    if (png_image_read_init(image) == 0) {
        std::fclose(file);
        return 0;
    }
    image->opaque->png_ptr->io_ptr = file;
    image->opaque->owned_file = 1;
    return png_safe_execute(image, png_image_read_header, image);
}

int png_image_begin_read_from_memory(png_imagep image,
                                     png_const_voidp memory,
                                     png_size_t size) {
    int check = BeginCheck(
        image, "png_image_begin_read_from_memory: incorrect PNG_IMAGE_VERSION",
        "png_image_begin_read_from_memory: invalid argument",
        memory != nullptr && size != 0);
    if (check >= 0) return check;
    if (png_image_read_init(image) == 0) return 0;
    image->opaque->memory = static_cast<png_const_bytep>(memory);
    image->opaque->size = size;
    image->opaque->png_ptr->io_ptr = image;
    image->opaque->png_ptr->read_data_fn = png_image_memory_read;
    return png_safe_execute(image, png_image_read_header, image);
}

void png_image_memory_read(png_structp png_ptr, png_bytep data,
                           png_size_t length) {
    if (png_ptr == nullptr) return;
    png_imagep image = static_cast<png_imagep>(png_ptr->io_ptr);
    if (image == nullptr || image->opaque == nullptr)
        png_error(png_ptr, "invalid memory read");
    png_control* control = image->opaque;
    if (control->memory == nullptr || control->size < length)
        png_error(png_ptr, "read beyond end of data");
    std::memcpy(data, control->memory, length);
    control->memory += length;
    control->size -= length;
}

int png_image_read_header(png_voidp arg) {
    png_imagep image = static_cast<png_imagep>(arg);
    png_structp png_ptr = image->opaque->png_ptr;
    png_infop info_ptr = image->opaque->info_ptr;
    png_set_benign_errors(png_ptr, 1);
    png_read_info(png_ptr, info_ptr);
    image->width = png_ptr->width;
    image->height = png_ptr->height;
    png_uint_32 format = 0;
    if ((png_ptr->color_type & 4) != 0 || png_ptr->num_trans > 0) format |= 1;
    if ((png_ptr->color_type & 2) != 0) format |= 2;
    if (png_ptr->bit_depth == 16) format |= 4;
    if ((png_ptr->color_type & 1) != 0) format |= 8;
    image->format = format;
    if ((format & 2) != 0 &&
        (png_ptr->colorspace.flags & 0x8042) == 2)
        image->flags |= 1;
    png_uint_32 entries;
    if ((png_ptr->color_type & 1) != 0)
        entries = png_ptr->num_palette;
    else if (png_ptr->color_type == 0)
        entries = 1u << png_ptr->bit_depth;
    else
        entries = 256;
    if (entries > 256) entries = 256;
    image->colormap_entries = entries;
    return 1;
}

int png_image_finish_read(png_imagep image, png_const_colorp background,
                          png_voidp buffer, png_int_32 row_stride,
                          png_voidp colormap) {
    if (image == nullptr) return 0;
    if (image->version != 1)
        return png_image_error(
            image, "png_image_finish_read: damaged PNG_IMAGE_VERSION");
    png_uint_32 format = image->format;
    png_uint_32 channels = (format & 8) != 0 ? 1 : (format & 3) + 1;
    if (image->width > 0x7fffffffu / channels)
        return png_image_error(image,
                               "png_image_finish_read: row_stride too large");
    png_int_32 min_stride = png_int_32(channels * image->width);
    if (row_stride == 0) row_stride = min_stride;
    png_int_32 abs_stride = row_stride < 0 ? -row_stride : row_stride;
    if (abs_stride < min_stride || buffer == nullptr ||
        image->opaque == nullptr)
        return png_image_error(image,
                               "png_image_finish_read: invalid argument");
    png_uint_32 bytes_per_channel =
        (format & 8) != 0 ? 1 : ((format >> 2) & 1) + 1;
    if (image->width != 0 &&
        image->height > (0xffffffffu / bytes_per_channel) / image->width)
        return png_image_error(image,
                               "png_image_finish_read: image too large");
    if ((format & 8) != 0 &&
        (colormap == nullptr || image->colormap_entries == 0))
        return png_image_error(
            image, "png_image_finish_read[color-map]: no color-map");

    png_image_display display{};
    display.image = image;
    display.buffer = buffer;
    display.row_stride = row_stride;
    display.colormap = colormap;
    display.background = background;

    int result;
    if ((format & 8) == 0) {
        result = png_safe_execute(image, png_image_read_direct, &display);
    } else if (png_safe_execute(image, png_image_read_colormap,
                                &display) == 0) {
        result = 0;
    } else {
        result = png_safe_execute(image, png_image_read_colormapped,
                                  &display) != 0;
    }
    png_image_free(image);
    return result;
}

}  // extern "C"
namespace {
void SetFirstRow(png_image_display* display) {
    png_imagep image = display->image;
    std::int64_t step = display->row_stride;
    if ((image->format & 4) != 0 && (image->format & 8) == 0) step <<= 1;
    display->row_step = step;
    png_bytep first = static_cast<png_bytep>(display->buffer);
    if (step < 0 && image->height > 0)
        first += -step * (image->height - 1);
    display->first_row = first;
}

void KeepUnknown(png_structp png_ptr) {
    png_set_keep_unknown_chunks(png_ptr, 1, nullptr, -1);
    png_set_keep_unknown_chunks(
        png_ptr, 0, reinterpret_cast<png_const_bytep>("bKGD"), 6);
}

void StartRowOrAppError(png_structp png_ptr, png_infop info_ptr) {
    if ((png_ptr->flags & kFlagRowStarted) != 0)
        png_app_error(png_ptr,
                      "png_read_update_info/png_start_read_image: "
                      "duplicate call");
    else {
        png_read_start_row(png_ptr);
        png_read_transform_info(png_ptr, info_ptr);
    }
}
}  // namespace
extern "C" {

int png_image_read_direct(png_voidp arg) {
    png_image_display* display = static_cast<png_image_display*>(arg);
    png_imagep image = display->image;
    png_structp png_ptr = PngOf(display);
    png_infop info_ptr = InfoOf(display);
    png_uint_32 format = image->format;

    png_uint_32 input_format = 0;
    if ((png_ptr->color_type & 4) != 0 || png_ptr->num_trans > 0)
        input_format |= 1;
    if ((png_ptr->color_type & 2) != 0) input_format |= 2;
    if (png_ptr->bit_depth == 16) input_format |= 4;
    png_uint_32 change = (input_format & ~8u) ^ format;
    int compose = 0;
    int background_needed = 0;
    png_fixed_point output_gamma = (format & 4) != 0 ? 100000 : -1;
    int alpha_mode = 0;
    if ((change & 0x40) != 0)
        alpha_mode = 2;
    else if ((format & 4) != 0)
        alpha_mode = (input_format & 1) != 0 ? 1 : 0;

    png_set_expand(png_ptr);
    if ((change & 2) != 0) {
        if ((format & 2) != 0) {
            png_set_gray_to_rgb(png_ptr);
            compose = 0;
        } else {
            png_set_rgb_to_gray_fixed(png_ptr, 1, -1, -1);
            compose = (input_format & 1) != 0 ? 1 : 0;
        }
        change &= ~2u;
    }
    png_fixed_point gamma_arg = -1;
    if ((input_format & 4) != 0 && (image->flags & 4) == 0)
        gamma_arg = 100000;
    png_set_alpha_mode_fixed(png_ptr, 0, gamma_arg);
    // Batch56: ASSOC_ALPHA (0x40) dibersihkan dari change
    // segera sesudah alpha_mode pertama (ditangani
    // alpha_mode=2), bukan hanya di cabang linear/add-
    // alpha. TERAMATI disasm 0x297534 and w22,w28,~0x40
    // + batch55 direct6 fmt 0x42 orig malloc(90) lanjut
    // StartRow vs rev error unsupported transformation.
    change &= ~0x40u;

    if (compose != 0) {
        png_fixed_point gamma = 0;
        if (png_muldiv(&gamma, output_gamma, png_ptr->colorspace.gamma,
                       100000) != 0 &&
            png_gamma_significant(gamma) == 0)
            compose = 0;
        if (alpha_mode == 1) {
            alpha_mode = 0;
            compose = 2;
        }
    }
    if ((change & 4) != 0) {
        if ((format & 4) != 0)
            png_set_expand_16(png_ptr);
        else
            png_set_scale_16(png_ptr);
        change &= ~0x44u;
    }
    if ((change & 1) != 0) {
        if ((input_format & 1) != 0) {
            if (compose == 0) {
                if ((format & 4) != 0) {
                    png_set_strip_alpha(png_ptr);
                } else if (display->background != nullptr) {
                    png_color_16 bg{};
                    bg.index = 0;
                    bg.red = display->background->red;
                    bg.green = display->background->green;
                    bg.blue = display->background->blue;
                    bg.gray = display->background->green;
                    png_set_background_fixed(png_ptr, &bg, 1, 0, 0);
                } else {
                    background_needed = 1;
                    alpha_mode = 2;
                }
            } else {
                compose = 2;
            }
        } else {
            // Batch55: arg filler 1 = after (bit flags 0x80
            // set, terverifikasi set_filler lib2), 2 =
            // before/AFIRST (bit clear). Batch49 arg bool
            // terbalik + row at_start terbalik saling
            // mengompensasi piksel; batch54 direct7
            // snapshot flags orig 007050ca vs rev 0070504a
            // membuktikan bit orig set untuk filler-after.
            png_set_add_alpha(png_ptr, (format & 4) != 0 ? 0xffff : 0xff,
                              (format & 0x20) != 0 ? 2 : 1);
            if ((format & 0x20) == 0) change &= ~0x60u;
        }
        change &= ~1u;
    }
    png_set_alpha_mode_fixed(png_ptr, alpha_mode, output_gamma);
    if ((change & 0x10) != 0) {
        if ((format & 2) != 0) png_set_bgr(png_ptr);
        change &= ~0x10u;
    }
    if ((change & 0x20) != 0) {
        if ((format & 1) != 0 && compose != 2) png_set_swap_alpha(png_ptr);
        change &= ~0x20u;
    }
    if ((format & 4) != 0) png_set_swap(png_ptr);
    if (change != 0)
        png_error(png_ptr, "png_read_image: unsupported transformation");

    KeepUnknown(png_ptr);
    int passes = 0;
    if (compose != 2 && background_needed == 0)
        passes = png_set_interlace_handling(png_ptr);
    StartRowOrAppError(png_ptr, info_ptr);

    // Validasi format hasil transformasi, persis disasm orig
    // 0x2976c8-0x297784 (sebelumnya shortcut rev yang salah:
    // background_needed justru menambah bit alpha sehingga
    // RGBA->RGB tanpa background selalu "invalid
    // transformations"). Orig juga membersihkan bit BGR dari
    // format bila tak ada warna (0x2976a0) dan AFIRST bila
    // tak ada alpha (0x2976b0) sebelum membandingkan.
    png_uint_32 actual = 0;
    if ((info_ptr->color_type & 2) != 0)
        actual |= 2;
    if ((info_ptr->color_type & 4) != 0) {
        if (background_needed == 0 &&
            (compose != 2 || (format & 1) != 0))
            actual |= 1;
    } else if (background_needed != 0) {
        png_error(png_ptr, "png_image_read: alpha channel lost");
    }
    actual |= format & 0x40u;
    if (info_ptr->bit_depth == 16)
        actual |= 4;
    actual |= (png_ptr->transformations & 1u) << 4; // BGR
    if (compose == 2 && (format & 0x20) != 0)
        actual |= 0x20;
    if ((png_ptr->transformations & 0x20000u) != 0) {
        actual |= 0x20; // swap-alpha
        if (compose == 2)
            png_error(png_ptr,
                      "png_read_image: invalid transformations");
    } else if ((png_ptr->transformations & 0x1000000u) != 0) {
        // Batch55: bit 0x80 = filler AFTER, jadi AFIRST
        // hanya bila bit CLEAR (kembali ke kondisi
        // pra-batch54, kini konsisten dengan arg
        // add_alpha + row at_start yang juga dibalik;
        // batch54 kondisi set hanya benar karena arg
        // lama terbalik).
        if ((png_ptr->flags & 0x80u) == 0)
            actual |= 0x20;
        if (compose == 2 && (png_ptr->flags & 0x80u) == 0)
            png_error(png_ptr,
                      "png_read_image: invalid transformations");
    }
    png_uint_32 expected = format;
    if ((format & 2) == 0)
        expected &= ~0x10u;
    if ((format & 1) == 0)
        expected &= ~0x20u;
    if (actual != expected)
        png_error(png_ptr, "png_read_image: invalid transformations");

    SetFirstRow(display);
    int result = 1;
    if (background_needed != 0 || compose == 2) {
        display->row_buf = static_cast<png_bytep>(
            png_malloc(png_ptr, png_get_rowbytes(png_ptr, info_ptr)));
        result = png_safe_execute(
            image,
            background_needed != 0 ? png_image_read_composite
                                   : png_image_read_background,
            display);
        png_free(png_ptr, display->row_buf);
        display->row_buf = nullptr;
    } else {
        for (int pass = 0; pass < passes; pass++)
            for (png_uint_32 y = 0; y < image->height; y++)
                png_read_row(png_ptr,
                             display->first_row + y * display->row_step,
                             nullptr);
    }
    return result;
}

int png_image_read_colormapped(png_voidp arg) {
    png_image_display* display = static_cast<png_image_display*>(arg);
    png_imagep image = display->image;
    png_structp png_ptr = PngOf(display);
    png_infop info_ptr = InfoOf(display);
    KeepUnknown(png_ptr);
    int passes = 0;
    if (display->processing == 0)
        passes = png_set_interlace_handling(png_ptr);
    StartRowOrAppError(png_ptr, info_ptr);

    bool ok = false;
    switch (display->processing) {
        case 0:
            ok = (info_ptr->color_type == 3 || info_ptr->color_type == 0) &&
                 info_ptr->bit_depth == 8;
            break;
        case 1:
        case 2:
            ok = info_ptr->color_type == 4 && info_ptr->bit_depth == 8 &&
                 png_ptr->screen_gamma == 219232 &&
                 image->colormap_entries == 256;
            break;
        case 3:
            ok = info_ptr->color_type == 2 && info_ptr->bit_depth == 8 &&
                 png_ptr->screen_gamma == 219232 &&
                 image->colormap_entries == 216;
            break;
        case 4:
            ok = info_ptr->color_type == 6 && info_ptr->bit_depth == 8 &&
                 png_ptr->screen_gamma == 219232 &&
                 image->colormap_entries == 244;
            break;
        default:
            break;
    }
    if (!ok)
        png_error(png_ptr, "bad color-map processing (internal error)");

    SetFirstRow(display);
    if (display->processing == 0) {
        for (int pass = 0; pass < passes; pass++)
            for (png_uint_32 y = 0; y < image->height; y++)
                png_read_row(png_ptr,
                             display->first_row + y * display->row_step,
                             nullptr);
        return 1;
    }
    display->row_buf = static_cast<png_bytep>(
        png_malloc(png_ptr, png_get_rowbytes(png_ptr, info_ptr)));
    int result = png_safe_execute(image, png_image_read_and_map, display);
    png_free(png_ptr, display->row_buf);
    display->row_buf = nullptr;
    return result;
}

}  // extern "C"
namespace {
unsigned int Quantize6(unsigned int c) { return (c * 5 + 0x82) >> 8; }
}  // namespace
extern "C" {

int png_image_read_and_map(png_voidp arg) {
    png_image_display* display = static_cast<png_image_display*>(arg);
    int processing = display->processing;
    return ReadPasses(display, [&](png_uint_32 y, png_uint_32 xs,
                                   png_uint_32 xstep, png_uint_32 count) {
        png_bytep out = display->first_row + y * display->row_step;
        png_const_bytep in = display->row_buf;
        for (png_uint_32 i = 0; i < count; i++) {
            unsigned int index = 0;
            switch (processing) {
                case 1: {  // GA -> GA colormap (TERAMATI)
                    unsigned int gray = in[0], alpha = in[1];
                    in += 2;
                    if (alpha >= 0xe6)
                        index = (gray * 231 + 128) >> 8;
                    else if (alpha < 0x1a)
                        index = 231;
                    else
                        index = Quantize6(alpha) * 6 + Quantize6(gray) + 226;
                    break;
                }
                case 2: {  // GA -> gray+alpha khusus (TERAMATI)
                    unsigned int gray = in[0], alpha = in[1];
                    in += 2;
                    index = alpha == 0 ? 254 : (gray == 254 ? 255 : gray);
                    break;
                }
                case 3: {  // RGB -> cube 216
                    index = (Quantize6(in[0]) * 6 + Quantize6(in[1])) * 6 +
                            Quantize6(in[2]);
                    in += 3;
                    break;
                }
                case 4: {  // RGBA -> cube + alpha entries (TERAMATI)
                    unsigned int alpha = in[3];
                    if (alpha >= 0xc4) {
                        index = (Quantize6(in[0]) * 6 + Quantize6(in[1])) * 6 +
                                Quantize6(in[2]);
                    } else if (alpha < 0x40) {
                        index = 216;
                    } else {
                        // Hanya bit red yang dipakai (quirk TERAMATI).
                        int r = static_cast<signed char>(in[0]);
                        int idx = r < 0 ? 226 : 217;
                        if ((r & 0x40) == 0) idx += 9;
                        if (r < 0) idx += 3;
                        int add = int((unsigned(r) & 0x80) >> 7) +
                                  int((unsigned(r) >> 6) & 1);
                        if ((r & 0x40) == 0) idx += 3;
                        index = unsigned(idx + add);
                    }
                    in += 4;
                    break;
                }
                default:
                    break;
            }
            out[xs + i * xstep] = png_byte(index);
        }
    });
}

int png_image_read_composite(png_voidp arg) {
    png_image_display* display = static_cast<png_image_display*>(arg);
    png_uint_32 channels = (display->image->format & 2) != 0 ? 3 : 1;
    return ReadPasses(display, [&](png_uint_32 y, png_uint_32 xs,
                                   png_uint_32 xstep, png_uint_32 count) {
        png_bytep out = display->first_row + y * display->row_step;
        png_const_bytep in = display->row_buf;
        for (png_uint_32 i = 0; i < count; i++) {
            png_bytep dst = out + (xs + i * xstep) * channels;
            unsigned int alpha = in[channels];
            if (alpha == 255) {
                for (png_uint_32 c = 0; c < channels; c++) dst[c] = in[c];
            } else if (alpha != 0) {
                for (png_uint_32 c = 0; c < channels; c++) {
                    // Composite linear sRGB, rumus TERAMATI.
                    unsigned int w = (unsigned(in[c]) << 16) - in[c] +
                                     png_sRGB_table[dst[c]] * (255 - alpha);
                    unsigned int idx = w >> 15;
                    unsigned int v = png_sRGB_base[idx] +
                                     (((w & 0x7fff) * png_sRGB_delta[idx]) >> 12);
                    dst[c] = png_byte(v >> 8);
                }
            }
            in += channels + 1;
        }
    });
}

int png_image_read_background(png_voidp arg) {
    png_image_display* display = static_cast<png_image_display*>(arg);
    png_imagep image = display->image;
    png_structp png_ptr = PngOf(display);
    png_infop info_ptr = InfoOf(display);
    if ((png_ptr->transformations & 0x600000) == 0)
        png_error(png_ptr, "lost rgb to gray");
    if ((png_ptr->transformations & 0x80) != 0)
        png_error(png_ptr, "unexpected compose");
    if (png_get_channels(png_ptr, info_ptr) != 2)
        png_error(png_ptr, "lost/gained channels");
    if ((image->format & 5) == 1)
        png_error(png_ptr, "unexpected 8-bit transformation");
    if (info_ptr->bit_depth != 8 && info_ptr->bit_depth != 16)
        png_error(png_ptr, "unexpected bit depth");

    if (info_ptr->bit_depth == 8) {
        return ReadPasses(display, [&](png_uint_32 y, png_uint_32 xs,
                                       png_uint_32 xstep,
                                       png_uint_32 count) {
            png_bytep out = display->first_row + y * display->row_step;
            png_const_bytep in = display->row_buf;
            for (png_uint_32 i = 0; i < count; i++, in += 2) {
                png_bytep dst = out + xs + i * xstep;
                unsigned int gray = in[0], alpha = in[1];
                if (display->background != nullptr) {
                    // Quirk TERAMATI: gray latar = green.
                    unsigned int bg = display->background->green;
                    if (alpha == 0)
                        *dst = png_byte(bg);
                    else if (alpha == 255)
                        *dst = png_byte(gray);
                    else {
                        unsigned int w = (gray << 16) - gray +
                                         png_sRGB_table[bg] * (255 - alpha);
                        unsigned int idx = w >> 15;
                        unsigned int v =
                            png_sRGB_base[idx] +
                            (((w & 0x7fff) * png_sRGB_delta[idx]) >> 12);
                        *dst = png_byte(v >> 8);
                    }
                } else if (alpha == 255) {
                    *dst = png_byte(gray);
                } else if (alpha != 0) {
                    unsigned int w = (gray << 16) - gray +
                                     png_sRGB_table[*dst] * (255 - alpha);
                    unsigned int idx = w >> 15;
                    unsigned int v = png_sRGB_base[idx] +
                                     (((w & 0x7fff) * png_sRGB_delta[idx]) >> 12);
                    *dst = png_byte(v >> 8);
                }
            }
        });
    }
    // 16-bit GA -> gray (+alpha) 16-bit host order.
    bool alpha_first = (image->format & 0x21) == 0x21;
    bool has_alpha = (image->format & 1) != 0;
    png_uint_32 out_channels = has_alpha ? 2 : 1;
    return ReadPasses(display, [&](png_uint_32 y, png_uint_32 xs,
                                   png_uint_32 xstep, png_uint_32 count) {
        auto* out = reinterpret_cast<png_uint_16*>(
            display->first_row + y * display->row_step);
        auto* in = reinterpret_cast<png_uint_16*>(display->row_buf);
        for (png_uint_32 i = 0; i < count; i++, in += 2) {
            png_uint_16* dst = out + (xs + i * xstep) * out_channels;
            unsigned int gray = in[0], alpha = in[1];
            unsigned int result;
            if (alpha == 0)
                result = 0;
            else if (alpha == 0xffff)
                result = gray;
            else
                result = unsigned(
                    ((std::uint64_t(alpha) * gray + 0x7fff) * 0x80008001ull) >>
                    47);
            if (has_alpha && alpha_first) {
                dst[0] = png_uint_16(alpha);
                dst[1] = png_uint_16(result);
            } else {
                dst[0] = png_uint_16(result);
                if (has_alpha) dst[1] = png_uint_16(alpha);
            }
        }
    });
}

// ================= gamma / colormap =================

unsigned int decode_gamma(png_image_display* display, unsigned int value,
                          int encoding) {
    if (encoding == 3) encoding = display->encoding;
    if (encoding == 0) encoding = DetermineEncoding(display, 100000);
    switch (encoding) {
        case 1: return png_sRGB_table[value & 0xff];
        case 2: return value;
        case 3:
            return png_gamma_16bit_correct(value * 257, display->gamma) &
                   0xffff;
        case 4: return value * 257;
        default:
            png_error(PngOf(display), "unexpected encoding (internal error)");
    }
}

void png_create_colormap_entry(png_image_display* display, int index,
                               unsigned int r, unsigned int g, unsigned int b,
                               unsigned int a, int encoding) {
    png_structp png_ptr = PngOf(display);
    if (index < 0 || index >= 256)
        png_error(png_ptr, "color-map index out of range");
    png_uint_32 format = display->image->format;
    bool color = (format & 2) != 0;
    bool linear = (format & 4) != 0;
    png_uint_32 channels = (format & 3) + 1;
    png_uint_32 bytes = linear ? 2 : 1;

    if (encoding == 3) {
        if (display->encoding == 0) DetermineEncoding(display, 99999);
        encoding = display->encoding;
    }
    // Orig: switch encoding-1 di luar 1..4 jatuh ke tail yang
    // png_error "bad encoding (internal error)" (batch38 P3).
    if (encoding < 1 || encoding > 4)
        png_error(png_ptr, "bad encoding (internal error)");
    // Konversi ke linear 16-bit (encoding 2: nilai apa adanya).
    unsigned int in[3] = {r, g, b};
    unsigned int lin[3];
    for (int c = 0; c < 3; c++) {
        switch (encoding) {
            case 1: lin[c] = png_sRGB_table[in[c] & 0xff]; break;
            case 3:
                lin[c] = png_gamma_16bit_correct(in[c] * 257,
                                                 display->gamma) & 0xffff;
                break;
            case 2:
            case 4:
            default: lin[c] = in[c] * 257; break;
        }
    }
    unsigned int alpha16 = a * 257;

    // Nilai simpan per kanal warna (sebelum premultiply).
    unsigned int stored[3];
    int count = color ? 3 : 1;
    if (!color && (r != g || g != b)) {
        // Koefisien TERAMATI.
        std::uint64_t y = std::uint64_t(lin[0]) * 0x1b38 +
                          std::uint64_t(lin[1]) * 0x5b8a +
                          std::uint64_t(lin[2]) * 0x93e;
        unsigned int gray_lin = unsigned((y + 0x4000) >> 15);
        stored[0] = linear ? gray_lin
                           : (encoding == 2 ? (gray_lin >> 8)
                                            : EncodeSRGB(gray_lin));
    } else {
        for (int c = 0; c < count; c++) {
            unsigned int v = color ? lin[c] : lin[1];
            if (linear)
                stored[c] = v;
            else if (encoding == 2)
                stored[c] = in[color ? c : 1];
            else
                stored[c] = EncodeSRGB(v);
        }
    }
    unsigned int alpha_stored = linear ? alpha16 : a;
    if ((format & 1) != 0) {
        // Premultiply (shortcut: pada nilai simpan; binary
        // mempremultiply dalam domain linear untuk 16-bit).
        for (int c = 0; c < count; c++) {
            if (alpha16 == 0)
                stored[c] = 0;
            else if (alpha16 < 0xfffe) {
                if (linear)
                    stored[c] = unsigned(
                        ((std::uint64_t(stored[c]) * alpha16 + 0x7fff) *
                         0x80008001ull) >> 47);
                else
                    stored[c] = (stored[c] * a + 127) / 255;
            }
        }
    }
    if (color && (format & 0x10) != 0) {
        unsigned int t = stored[0];
        stored[0] = stored[2];
        stored[2] = t;
    }
    png_bytep entry = static_cast<png_bytep>(display->colormap) +
                      index * channels * bytes;
    auto put = [&](int slot, unsigned int v) {
        if (bytes == 2)
            reinterpret_cast<png_uint_16*>(entry)[slot] = png_uint_16(v);
        else
            entry[slot] = png_byte(v);
    };
    bool alpha_first = (format & 0x21) == 0x21;
    int base = (format & 1) != 0 && alpha_first ? 1 : 0;
    for (int c = 0; c < count; c++) put(base + c, stored[c]);
    if ((format & 1) != 0) put(alpha_first ? 0 : count, alpha_stored);
}

int make_ga_colormap(png_image_display* display) {
    for (int i = 0; i <= 230; i++) {
        unsigned int gray = unsigned((i * 256 + 115) / 231);  // TERAMATI
        png_create_colormap_entry(display, i, gray, gray, gray, 255, 1);
    }
    png_create_colormap_entry(display, 231, 255, 255, 255, 0, 1);
    int index = 232;
    for (int alpha : {51, 102, 153, 204})
        for (int gray : {0, 51, 102, 153, 204, 255})
            png_create_colormap_entry(display, index++, unsigned(gray),
                                      unsigned(gray), unsigned(gray),
                                      unsigned(alpha), 1);
    return 256;
}

int make_rgb_colormap(png_image_display* display) {
    int index = 0;
    for (int r : {0, 51, 102, 153, 204, 255})
        for (int g : {0, 51, 102, 153, 204, 255})
            for (int b : {0, 51, 102, 153, 204, 255})
                png_create_colormap_entry(display, index++, unsigned(r),
                                          unsigned(g), unsigned(b), 255, 1);
    return 216;
}

int png_image_read_colormap(png_voidp arg) {
    // Shortcut berkomentar: cabang-cabang besar binary (4736 byte)
    // diimplementasikan ekuivalen per color_type, bukan transkripsi
    // semua cabang compiler. Pesan error & tail validation TERAMATI.
    png_image_display* display = static_cast<png_image_display*>(arg);
    png_imagep image = display->image;
    png_structp png_ptr = PngOf(display);
    png_uint_32 format = image->format;
    bool out_alpha = (format & 1) != 0;
    bool out_color = (format & 2) != 0;
    bool out_linear = (format & 4) != 0;
    bool in_alpha = (png_ptr->color_type & 4) != 0 || png_ptr->num_trans > 0;

    if (in_alpha && !out_alpha && !out_linear &&
        display->background == nullptr)
        png_error(png_ptr,
                  "background color must be supplied to remove "
                  "alpha/transparency");
    if ((png_ptr->colorspace.flags & 1) == 0) {
        png_ptr->colorspace.gamma =
            (png_ptr->bit_depth == 16 && (image->flags & 4) == 0) ? 100000
                                                                  : 45455;
        png_ptr->colorspace.flags |= 1;
    }

    int entries = 0;
    int processing = 0;
    int background_index = 256;
    auto need = [&](int n, png_const_charp msg) {
        if (n > int(image->colormap_entries)) png_error(png_ptr, msg);
    };
    auto gray_ramp = [&](int n, int encoding = 3) {
        for (int i = 0; i < n; i++) {
            unsigned int v = n > 1 ? unsigned(i * 255 / (n - 1)) : 0;
            png_create_colormap_entry(display, i, v, v, v, 255,
                                      encoding);
        }
        return n;
    };
    // Batch63: jalur processing 0 orig (GA tanpa alpha
    // 0x29610c, RGB/RGBA tanpa warna 0x2966b4) memasang
    // background abu-abu dari byte green background
    // (w24) lewat png_set_background_fixed(bg,1,0,0)
    // sebelum alpha-mode; rev lama tidak memasangnya.
    auto set_bg_gray = [&]() {
        png_color_16 bg{};
        unsigned int g = display->background
                             ? display->background->green
                             : 255;
        bg.red = bg.green = bg.blue = bg.gray =
            png_uint_16(g);
        png_set_background_fixed(png_ptr, &bg, 1, 0, 0);
    };

    switch (png_ptr->color_type) {
        case 3: {  // palette
            entries = png_ptr->num_palette;
            need(entries, "palette color-map: too few entries");
            for (int i = 0; i < entries; i++) {
                unsigned int a = i < png_ptr->num_trans &&
                                         png_ptr->trans_alpha != nullptr
                                     ? png_ptr->trans_alpha[i]
                                     : 255;
                png_create_colormap_entry(display, i, png_ptr->palette[i].red,
                                          png_ptr->palette[i].green,
                                          png_ptr->palette[i].blue, a, 3);
            }
            if (png_ptr->num_trans > 0 && out_alpha)
                png_set_tRNS_to_alpha(png_ptr);
            processing = 0;
            background_index = 256;
            break;
        }
        case 0: {  // gray
            if (png_ptr->bit_depth <= 8) {
                entries = 1 << png_ptr->bit_depth;
                need(entries, "gray[8] color-map: too few entries");
                entries = gray_ramp(entries);
                if (png_ptr->bit_depth < 8) png_set_packing(png_ptr);
            } else {
                entries = 256;
                need(entries, "gray[16] color-map: too few entries");
                entries = gray_ramp(entries);
            }
            processing = 0;
            background_index = 256;
            break;
        }
        case 4: {  // gray+alpha
            // Batch63 TERAMATI disasm 0x2960f4: out_alpha ->
            // make_ga_colormap, processing 1, bg 231
            // (0x296694/0x297018); tanpa alpha -> gray ramp
            // 256 encoding 1 + set_background, processing 0
            // (0x29610c/0x296684). Pemetaan lama (2/1)
            // terbalik. Cabang out_color + background
            // non-abu (0x296d7c, komposit 231+25) BELUM
            // ditranskripsi; jalur di bawah untuk itu
            // masih pendekatan processing 0.
            need(256, out_alpha ? "gray+alpha color-map: too few entries"
                                : "gray-alpha color-map: too few entries");
            if (out_alpha) {
                entries = make_ga_colormap(display);
                processing = 1;
                background_index = 231;
            } else {
                entries = gray_ramp(256, 1);
                set_bg_gray();
                processing = 0;
                background_index = 256;
            }
            break;
        }
        case 2: {  // RGB
            if (out_color) {
                need(216, "rgb color-map: too few entries");
                entries = make_rgb_colormap(display);
                processing = 3;
                background_index = 256;
            } else {
                // Batch63 TERAMATI 0x296030/0x296574: tanpa
                // warna -> rgb_to_gray; tRNS + out_alpha ->
                // make_ga processing 1; selain itu gray
                // ramp + set_background processing 0.
                need(256, "rgb[gray] color-map: too few entries");
                png_set_rgb_to_gray_fixed(png_ptr, 1, -1, -1);
                if (png_ptr->num_trans > 0 && out_alpha) {
                    entries = make_ga_colormap(display);
                    processing = 1;
                    background_index = 231;
                } else {
                    entries = gray_ramp(256);
                    if (png_ptr->num_trans > 0) set_bg_gray();
                    processing = 0;
                    background_index = 256;
                }
            }
            break;
        }
        case 6: {  // RGBA
            if (out_color) {
                need(244, out_alpha
                              ? "rgb+alpha color-map: too few entries"
                              : "rgb-alpha color-map: too few entries");
                entries = make_rgb_colormap(display);
                png_create_colormap_entry(display, 216, 255, 255, 255, 0, 1);
                for (int i = 217; i < 244; i++) {
                    unsigned int v = unsigned((i - 217) * 255 / 26);
                    png_create_colormap_entry(display, i, v, v, v, 128, 1);
                }
                entries = 244;
                processing = 4;
                background_index = 216;
            } else {
                // Batch63 TERAMATI 0x296048/0x296580: tanpa
                // warna -> rgb_to_gray; out_alpha ->
                // make_ga processing 1 bg 231; tanpa alpha
                // -> gray ramp + set_background processing
                // 0. Pemetaan lama (2/1) terbalik.
                need(256, "rgb[ga] color-map: too few entries");
                png_set_rgb_to_gray_fixed(png_ptr, 1, -1, -1);
                if (out_alpha) {
                    entries = make_ga_colormap(display);
                    processing = 1;
                    background_index = 231;
                } else {
                    entries = gray_ramp(256);
                    set_bg_gray();
                    processing = 0;
                    background_index = 256;
                }
            }
            break;
        }
        default:
            png_error(png_ptr, "invalid PNG color type");
    }

    // Batch57: alpha-mode TIDAK dipanggil untuk palette
    // dan gray bit_depth<=8. TERAMATI disasm orig
    // png_image_read_colormap 0x295f54: satu-satunya call
    // png_set_alpha_mode_fixed di 0x297030 (mode 0, gamma
    // 219232); jalur palette + gray<=8 selesai di packing
    // check 0x296d0c lalu 0x296d34 b 0x297034 melewati call
    // itu, sedangkan RGB/RGBA/GA/gray16 masuk 0x297020.
    // Batch56 colormap kind4 (gray4): orig flags=00700000
    // screenGamma=0 vs rev flags=00704000 screenGamma=
    // 219232 (rtran_begin menyetel 0x4000 dari screen_gamma).
    if (!(png_ptr->color_type == 3 ||
          (png_ptr->color_type == 0 && png_ptr->bit_depth <= 8)))
        png_set_alpha_mode_fixed(png_ptr, 0, 219232);
    if (png_ptr->bit_depth >= 9) png_set_scale_16(png_ptr);
    if (entries > 256 || entries > int(image->colormap_entries))
        png_error(png_ptr, "color map overflow (BAD internal error)");
    image->colormap_entries = png_uint_32(entries);
    if (processing < 0 || processing > 4)
        png_error(png_ptr, "bad processing option (internal error)");
    bool bg_ok = false;
    switch (processing) {
        case 0:
        case 3: bg_ok = background_index == 256; break;
        case 1: bg_ok = background_index == 231; break;
        case 2: bg_ok = background_index == 254 && background_index < entries; break;
        case 4: bg_ok = background_index == 216; break;
    }
    if (!bg_ok) png_error(png_ptr, "bad background index (internal error)");
    display->processing = processing;
    return 1;
}

}  // extern "C"

// ---- audit storage rev tak terdefinisi (undefined-only arsip rev,
// 636 objek global symtab asli; sisa sesudah wave32/33) ----
// Definisi storage 3 simbol yang sebelumnya hanya extern di
// semua TU: referensi rev mengikat objek libGTASA.so asli dan
// rev_<nama> adapter tidak ada. Ukuran/alamat/init persis
// symtab+.data/.rodata asli (TERAMATI dari ELF target); .bss
// nol. Objek .data berrelokasi pointer diisi string literal /
// alamat callback yang sama dengan target relokasi aslinya.
// Storage byte (bukan tipe canonical) agar layout header tidak
// berubah; alignas(16) >= alignment alamat asli mana pun.
// png_sRGB_base 0x714ba4 R 1024 B (source-only)
alignas(16) unsigned char revstor_313_png_sRGB_base[1024] asm("png_sRGB_base") = {
    128,0,246,6,55,13,36,18,43,22,164,25,189,28,138,31,
    28,34,130,36,193,38,223,40,225,42,202,44,159,46,96,48,
    16,50,177,51,66,53,200,54,66,56,177,57,21,59,113,60,
    196,61,14,63,82,64,141,65,194,66,241,67,26,69,61,70,
    90,71,114,72,134,73,149,74,159,75,165,76,167,77,165,78,
    159,79,150,80,137,81,121,82,101,83,79,84,53,85,25,86,
    249,86,215,87,179,88,139,89,98,90,54,91,7,92,215,92,
    164,93,111,94,56,95,255,95,196,96,135,97,72,98,8,99,
    198,99,130,100,60,101,245,101,172,102,97,103,21,104,199,104,
    120,105,40,106,214,106,131,107,47,108,217,108,130,109,41,110,
    208,110,117,111,25,112,188,112,93,113,254,113,157,114,60,115,
    217,115,117,116,17,117,171,117,68,118,221,118,116,119,10,120,
    160,120,52,121,200,121,91,122,237,122,126,123,14,124,158,124,
    45,125,186,125,71,126,212,126,95,127,234,127,116,128,253,128,
    134,129,14,130,149,130,28,131,161,131,39,132,171,132,47,133,
    178,133,53,134,182,134,56,135,184,135,57,136,184,136,55,137,
    181,137,51,138,176,138,45,139,169,139,36,140,159,140,26,141,
    148,141,13,142,134,142,254,142,118,143,237,143,100,144,219,144,
    81,145,198,145,59,146,175,146,36,147,151,147,10,148,125,148,
    239,148,97,149,210,149,67,150,180,150,36,151,147,151,3,152,
    114,152,224,152,78,153,188,153,41,154,150,154,2,155,110,155,
    218,155,69,156,176,156,27,157,133,157,239,157,89,158,194,158,
    43,159,147,159,251,159,99,160,203,160,50,161,153,161,255,161,
    101,162,203,162,49,163,150,163,251,163,95,164,195,164,39,165,
    139,165,238,165,81,166,180,166,23,167,121,167,219,167,60,168,
    157,168,254,168,95,169,192,169,32,170,128,170,223,170,63,171,
    158,171,252,171,91,172,185,172,23,173,117,173,211,173,48,174,
    141,174,234,174,70,175,162,175,254,175,90,176,182,176,17,177,
    108,177,199,177,33,178,124,178,214,178,48,179,137,179,227,179,
    60,180,149,180,238,180,70,181,158,181,247,181,78,182,166,182,
    254,182,85,183,172,183,3,184,89,184,176,184,6,185,92,185,
    178,185,7,186,93,186,178,186,7,187,92,187,176,187,5,188,
    89,188,173,188,1,189,84,189,168,189,251,189,78,190,161,190,
    244,190,70,191,152,191,235,191,61,192,142,192,224,192,50,193,
    131,193,212,193,37,194,118,194,198,194,23,195,103,195,183,195,
    7,196,87,196,166,196,246,196,69,197,148,197,227,197,50,198,
    128,198,207,198,29,199,107,199,185,199,7,200,85,200,162,200,
    239,200,61,201,138,201,215,201,35,202,112,202,188,202,9,203,
    85,203,161,203,237,203,56,204,132,204,208,204,27,205,102,205,
    177,205,252,205,71,206,145,206,220,206,38,207,112,207,186,207,
    4,208,78,208,152,208,225,208,42,209,116,209,189,209,6,210,
    79,210,151,210,224,210,40,211,113,211,185,211,1,212,73,212,
    145,212,217,212,32,213,104,213,175,213,246,213,61,214,132,214,
    203,214,18,215,89,215,159,215,229,215,44,216,114,216,184,216,
    254,216,68,217,137,217,207,217,20,218,90,218,159,218,228,218,
    41,219,110,219,179,219,247,219,60,220,128,220,197,220,9,221,
    77,221,145,221,213,221,25,222,92,222,160,222,227,222,39,223,
    106,223,173,223,240,223,51,224,118,224,185,224,251,224,62,225,
    128,225,195,225,5,226,71,226,137,226,203,226,13,227,79,227,
    144,227,210,227,19,228,85,228,150,228,215,228,24,229,89,229,
    154,229,219,229,28,230,92,230,157,230,221,230,29,231,94,231,
    158,231,222,231,30,232,94,232,157,232,221,232,29,233,92,233,
    156,233,219,233,26,234,89,234,152,234,215,234,22,235,85,235,
    148,235,210,235,17,236,79,236,142,236,204,236,10,237,72,237,
    134,237,196,237,2,238,64,238,126,238,187,238,249,238,54,239,
    116,239,177,239,238,239,43,240,104,240,165,240,226,240,31,241,
    92,241,152,241,213,241,17,242,78,242,138,242,198,242,3,243,
    63,243,123,243,183,243,242,243,46,244,106,244,166,244,225,244,
    29,245,88,245,147,245,207,245,10,246,69,246,128,246,187,246,
    246,246,49,247,108,247,166,247,225,247,27,248,86,248,144,248,
    203,248,5,249,63,249,121,249,179,249,237,249,39,250,97,250,
    155,250,212,250,14,251,72,251,129,251,187,251,244,251,45,252,
    102,252,160,252,217,252,18,253,75,253,132,253,188,253,245,253,
    46,254,102,254,159,254,215,254,16,255,72,255,129,255,185,255,
};
// png_sRGB_delta 0x714fa4 R 512 B (source-only)
alignas(16) unsigned char revstor_314_png_sRGB_delta[512] asm("png_sRGB_delta") = {
    207,201,158,129,113,100,90,82,77,72,68,64,61,59,56,54,
    52,50,49,47,46,45,43,42,41,40,39,39,38,37,36,36,
    35,34,34,33,33,32,32,31,31,30,30,30,29,29,28,28,
    28,27,27,27,27,26,26,26,25,25,25,25,24,24,24,24,
    23,23,23,23,23,22,22,22,22,22,22,21,21,21,21,21,
    21,20,20,20,20,20,20,20,20,19,19,19,19,19,19,19,
    19,18,18,18,18,18,18,18,18,18,18,17,17,17,17,17,
    17,17,17,17,17,17,16,16,16,16,16,16,16,16,16,16,
    16,16,16,16,15,15,15,15,15,15,15,15,15,15,15,15,
    15,15,15,15,14,14,14,14,14,14,14,14,14,14,14,14,
    14,14,14,14,14,14,14,13,13,13,13,13,13,13,13,13,
    13,13,13,13,13,13,13,13,13,13,13,13,13,13,12,12,
    12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,
    12,12,12,12,12,12,12,12,12,12,12,12,11,11,11,11,
    11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,
    11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,
    11,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,
    10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,
    10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,10,
    10,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,
    9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,
    9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,
    9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,
    9,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
    8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
    8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
    8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
    8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
    8,8,8,8,8,8,8,8,8,7,7,7,7,7,7,7,
    7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
    7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
    7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
};
// png_sRGB_table 0x7149a4 R 512 B (source-only)
alignas(16) unsigned char revstor_315_png_sRGB_table[512] asm("png_sRGB_table") = {
    0,0,20,0,40,0,60,0,80,0,99,0,119,0,139,0,
    159,0,179,0,199,0,219,0,241,0,8,1,32,1,57,1,
    84,1,111,1,140,1,171,1,202,1,235,1,14,2,50,2,
    87,2,125,2,165,2,206,2,249,2,37,3,83,3,130,3,
    179,3,229,3,24,4,77,4,132,4,188,4,246,4,50,5,
    111,5,173,5,237,5,47,6,115,6,184,6,254,6,71,7,
    145,7,221,7,42,8,122,8,202,8,29,9,114,9,200,9,
    32,10,121,10,213,10,50,11,145,11,242,11,85,12,186,12,
    32,13,136,13,242,13,94,14,204,14,60,15,174,15,33,16,
    151,16,14,17,136,17,3,18,128,18,0,19,129,19,4,20,
    137,20,16,21,154,21,37,22,178,22,65,23,211,23,102,24,
    251,24,147,25,44,26,200,26,102,27,6,28,167,28,76,29,
    242,29,154,30,68,31,241,31,160,32,80,33,4,34,185,34,
    112,35,42,36,229,36,163,37,100,38,38,39,235,39,177,40,
    123,41,70,42,20,43,227,43,182,44,138,45,97,46,58,47,
    21,48,242,48,210,49,180,50,153,51,128,52,105,53,85,54,
    66,55,51,56,37,57,26,58,18,59,11,60,7,61,6,62,
    7,63,10,64,16,65,24,66,35,67,48,68,63,69,81,70,
    101,71,124,72,149,73,177,74,207,75,240,76,19,78,57,79,
    97,80,140,81,185,82,233,83,27,85,80,86,135,87,193,88,
    254,89,61,91,126,92,194,93,9,95,82,96,158,97,237,98,
    62,100,145,101,232,102,64,104,156,105,250,106,91,108,190,109,
    36,111,141,112,248,113,102,115,215,116,74,118,192,119,57,121,
    180,122,50,124,179,125,55,127,189,128,70,130,209,131,95,133,
    240,134,132,136,27,138,180,139,80,141,239,142,144,144,53,146,
    220,147,134,149,50,151,226,152,148,154,73,156,1,158,187,159,
    121,161,57,163,252,164,194,166,139,168,86,170,37,172,246,173,
    202,175,161,177,123,179,87,181,55,183,25,185,255,186,231,188,
    210,190,192,192,177,194,165,196,156,198,149,200,146,202,145,204,
    148,206,153,208,161,210,173,212,187,214,204,216,224,218,247,220,
    17,223,46,225,78,227,113,229,151,231,192,233,236,235,27,238,
    77,240,130,242,186,244,245,246,51,249,116,251,184,253,255,255,
};
