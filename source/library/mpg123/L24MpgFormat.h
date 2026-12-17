// L24_mpg123: mpg123 1.13.3 format.c + synth.h + synth_ntom.h +
// id3.c (52 functions), reversed from libGTASA.so
// (SHA-256 ab39a4ce...073355) disassembly/DWARF. Status:
// reversed, NOT verified on device.
//
// Layouts are byte offsets into the opaque mpg123_handle
// (DWARF size 0xb820), taken from the disassembly:
//   buffer.data 0xb458, buffer.fill 0xb468
//   af.encoding 0xb478, af.encsize 0xb47c, af.channels 0xb480,
//   af.rate 0xb488 (DWARF audioformat: encoding/encsize/
//   channels/rate at 0/4/8/0x10, size 0x18)
//   p.verbose 0xb578, p.flags 0xb580, p.force_rate 0xb588,
//   p.allowed[2][10][12] 0xb5b0, err 0xb6c8
//   id3_changed 0xb768 (byte), id3v2 0xb770 (size 0x60)
//   bo 0x485c, buffs[2][2] ptrs 0x4830, decwin 0x4870,
//   have_eq 0x4878, equalizer[2][32] 0x4880, conv16to8 0x4ab0
//   ntom_phase[2] 0x91c0, ntom_step 0x91d0, stereo 0x9410,
//   rva mode/gain 0x94e0.., reader vtable ptr 0xb4c8
// mpg123_string { char *p; size_t size; size_t fill; } (0x18)
// mpg123_text { char lang[3]; char id[4]; pad;
//               mpg123_string description; mpg123_string text; }
//               size 0x38, description at +8, text at +0x20.
#pragma once

#include <cstddef>
#include <cstdint>

extern "C" {

// --- format.c ---
void mpg123_rates(const long **rates, std::size_t *count);
void mpg123_encodings(const int **encodings, std::size_t *count);
int mpg123_encsize(int encoding);
int INT123_frame_output_format(void *fr);
int mpg123_format_none(void *mh);
int mpg123_fmt_none(void *fmt);
int mpg123_format_all(void *mh);
int mpg123_fmt_all(void *fmt);
int mpg123_format(void *mh, long rate, int channels, int encodings);
int mpg123_fmt(void *fmt, long rate, int channels, int encodings);
int mpg123_format_support(void *mh, long rate, int encoding);
int mpg123_fmt_support(void *fmt, long rate, int encoding);
void INT123_invalidate_format(void *af);
long samples_to_storage(void *fr, long samples);
long INT123_samples_to_bytes(void *fr, long samples);
long INT123_bytes_to_samples(void *fr, long bytes);
void postprocess_buffer(void *fr);

// --- id3.c ---
void INT123_init_id3(void *fr);
void INT123_exit_id3(void *fr);
void INT123_reset_id3(void *fr);
void INT123_id3_link(void *fr);
void INT123_id3_to_utf8(void *sb, unsigned char encoding,
                        const unsigned char *src, std::size_t size,
                        int verbose);
int INT123_parse_new_id3(void *fr, unsigned char major);
void convert_latin1(void *sb, const unsigned char *src,
                    std::size_t size, int verbose);
void convert_utf16bom(void *sb, const unsigned char *src,
                      std::size_t size, int verbose);
void convert_utf8(void *sb, const unsigned char *src,
                  std::size_t size, int verbose);
int check_bom(const unsigned char **src, std::size_t *size);
void store_id3_text(void *sb, const unsigned char *src,
                    std::size_t size, int verbose, int plain);

// --- synth.h / synth_ntom.h ---
// real is double in this build (TERAMATI: 8-byte samples,
// equalizer/bandPtr strides of 8).
int INT123_synth_1to1(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_2to1(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_4to1(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_ntom_mono(double *bandPtr, void *fr);
int INT123_synth_ntom(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_ntom_m2s(double *bandPtr, void *fr);
int INT123_synth_1to1_8bit(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_2to1_8bit(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_4to1_8bit(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_ntom_8bit_mono(double *bandPtr, void *fr);
int INT123_synth_ntom_8bit(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_ntom_8bit_m2s(double *bandPtr, void *fr);
int INT123_synth_1to1_real(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_2to1_real(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_4to1_real(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_ntom_real_mono(double *bandPtr, void *fr);
int INT123_synth_ntom_real(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_ntom_real_m2s(double *bandPtr, void *fr);
int INT123_synth_1to1_s32(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_2to1_s32(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_4to1_s32(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_ntom_s32_mono(double *bandPtr, void *fr);
int INT123_synth_ntom_s32(double *bandPtr, int channel, void *fr, int final);
int INT123_synth_ntom_s32_m2s(double *bandPtr, void *fr);

// Externals (other chunks, stubbed in tests only).
int freq_fit(void *fr, void *af, int enc_start, int enc_end);
void INT123_dct64(double *out0, double *out1, double *bandPtr);

} // extern "C"
