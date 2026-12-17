// L23_mpg123: mpg123 1.13.3 frame.c + synth_mono.h, reversed from
// libGTASA.so (SHA-256 ab39a4ce...355) disassembly/DWARF. Status: reversed.
// Handle layout is offset-exact (DWARF byte_size 0xb820); field names below
// are INFERENSI from upstream logic, offsets/widths are TERAMATI.
#pragma once
#include <cstdint>

struct L23MpgHandle { alignas(16) unsigned char raw[0xb820]; };
struct L23MpgPars { alignas(8) unsigned char raw[0x150]; };
struct L23MpgInfo { // written at these offsets by mpg123_info (TERAMATI)
    int32_t version; int32_t layer; int64_t rate; int32_t mode;
    int32_t mode_ext; int32_t framesize; int32_t flags; int32_t emphasis;
    int32_t bitrate; int32_t abr_rate; int32_t vbr;
};
static_assert(sizeof(L23MpgInfo) == 0x30, "info layout");

// Externals owned by other chunks (stubbed in tests only).
extern "C" void mpg123_fmt_all(L23MpgPars* mp);
extern "C" void INT123_exit_id3(L23MpgHandle* fr);

extern "C" {
// frame.c (26)
void INT123_frame_init(L23MpgHandle* fr);
void INT123_frame_init_par(L23MpgHandle* fr, L23MpgPars* mp);
int mpg123_reset_eq(L23MpgHandle* fr);
void frame_fixed_reset(L23MpgHandle* fr);
L23MpgPars* mpg123_new_pars(int* error);
void mpg123_delete_pars(L23MpgPars* mp);
int INT123_frame_outbuffer(L23MpgHandle* fr);
int mpg123_replace_buffer(L23MpgHandle* fr, unsigned char* buf, int64_t size);
int INT123_frame_buffers(L23MpgHandle* fr);
int INT123_frame_buffers_reset(L23MpgHandle* fr);
int INT123_frame_fill_toc(L23MpgHandle* fr, const unsigned char* toc);
int INT123_frame_reset(L23MpgHandle* fr);
void INT123_frame_exit(L23MpgHandle* fr);
int mpg123_info(L23MpgHandle* fr, L23MpgInfo* info);
int64_t INT123_frame_index_find(L23MpgHandle* fr, int64_t offset, int64_t* frame_offset);
int64_t INT123_frame_ins2outs(L23MpgHandle* fr, int64_t ins);
int64_t INT123_frame_outs(L23MpgHandle* fr, int64_t frames);
int64_t INT123_frame_expect_outsamples(L23MpgHandle* fr);
int64_t INT123_frame_offset(L23MpgHandle* fr, int64_t outsamples);
void INT123_frame_set_frameseek(L23MpgHandle* fr, int64_t frame);
void INT123_frame_skip(L23MpgHandle* fr);
void INT123_frame_set_seek(L23MpgHandle* fr, int64_t sample);
int mpg123_volume_change(L23MpgHandle* fr, double change);
int mpg123_volume(L23MpgHandle* fr, double vol);
void INT123_do_rva(L23MpgHandle* fr);
int mpg123_getvolume(L23MpgHandle* fr, double* base, double* really, double* rva_db);
// synth_mono.h (24): bandPtr passed through to the stereo synth fn-ptr.
void INT123_synth_1to1_mono(const void* band, L23MpgHandle* fr);
void INT123_synth_1to1_m2s(const void* band, L23MpgHandle* fr);
void INT123_synth_2to1_mono(const void* band, L23MpgHandle* fr);
void INT123_synth_2to1_m2s(const void* band, L23MpgHandle* fr);
void INT123_synth_4to1_mono(const void* band, L23MpgHandle* fr);
void INT123_synth_4to1_m2s(const void* band, L23MpgHandle* fr);
void INT123_synth_1to1_8bit_mono(const void* band, L23MpgHandle* fr);
void INT123_synth_1to1_8bit_m2s(const void* band, L23MpgHandle* fr);
void INT123_synth_2to1_8bit_mono(const void* band, L23MpgHandle* fr);
void INT123_synth_2to1_8bit_m2s(const void* band, L23MpgHandle* fr);
void INT123_synth_4to1_8bit_mono(const void* band, L23MpgHandle* fr);
void INT123_synth_4to1_8bit_m2s(const void* band, L23MpgHandle* fr);
void INT123_synth_1to1_real_mono(const void* band, L23MpgHandle* fr);
void INT123_synth_1to1_real_m2s(const void* band, L23MpgHandle* fr);
void INT123_synth_2to1_real_mono(const void* band, L23MpgHandle* fr);
void INT123_synth_2to1_real_m2s(const void* band, L23MpgHandle* fr);
void INT123_synth_4to1_real_mono(const void* band, L23MpgHandle* fr);
void INT123_synth_4to1_real_m2s(const void* band, L23MpgHandle* fr);
void INT123_synth_1to1_s32_mono(const void* band, L23MpgHandle* fr);
void INT123_synth_1to1_s32_m2s(const void* band, L23MpgHandle* fr);
void INT123_synth_2to1_s32_mono(const void* band, L23MpgHandle* fr);
void INT123_synth_2to1_s32_m2s(const void* band, L23MpgHandle* fr);
void INT123_synth_4to1_s32_mono(const void* band, L23MpgHandle* fr);
void INT123_synth_4to1_s32_m2s(const void* band, L23MpgHandle* fr);
}
