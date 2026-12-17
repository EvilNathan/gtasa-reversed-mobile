// Host tests L23_mpg123. Stubs for externals live here only.
#include "../source/library/mpg123/L23MpgFrame.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %d: %s\n", __LINE__, #c); fails++; } } while (0)
template <typename T> T& F(void* b, int o) { return *reinterpret_cast<T*>(static_cast<unsigned char*>(b) + o); }

static int fmt_calls = 0, id3_calls = 0;
extern "C" void mpg123_fmt_all(L23MpgPars*) { fmt_calls++; }
extern "C" void INT123_exit_id3(L23MpgHandle*) { id3_calls++; }

// Fake stereo synth: writes pattern into outbuffer, advances outbytes.
static int synth_calls = 0, last_outchan = -1;
template <typename T, int N>
static void fake_synth(const void*, int, L23MpgHandle* fr, int outchan) {
    synth_calls++; last_outchan = outchan;
    T* out = reinterpret_cast<T*>(F<unsigned char*>(fr, 0xb458) + F<int64_t>(fr, 0xb468));
    for (int i = 0; i < 2 * N; i++) out[i] = T(i + 1);
    F<int64_t>(fr, 0xb468) += int64_t(2 * N * sizeof(T));
}
static void set_synth(L23MpgHandle* fr, int off, void* fn) { F<void*>(fr, off) = fn; }

int main() {
    auto* fr = static_cast<L23MpgHandle*>(std::calloc(1, sizeof(L23MpgHandle)));
    INT123_frame_init(fr);
    CHECK(fmt_calls == 1 && id3_calls == 1);
    CHECK(F<int32_t>(fr, 0x93d8) == 1 && F<int64_t>(fr, 0x91d0) == 0x8000);
    CHECK(F<double>(fr, 0xb6a8) == 1.0 && F<int64_t>(fr, 0xb6c0) == 4);
    CHECK(F<int32_t>(fr, 0xb6c8) == 0 && F<int32_t>(fr, 0xb6cc) == 1);
    CHECK(F<double>(fr, 0x4880) == 1.0 && F<double>(fr, 0x4a78) == 1.0);
    CHECK(F<int64_t>(fr, 0xb4b8) == -4 && F<double>(fr, 0x94d8) == -1.0);
    F<double>(fr, 0x4880) = 2.0;
    CHECK(mpg123_reset_eq(fr) == 0 && F<double>(fr, 0x4880) == 1.0 && F<int32_t>(fr, 0x4878) == 0);

    int err = -1;
    L23MpgPars* mp = mpg123_new_pars(&err);
    CHECK(mp && err == 0 && F<double>(mp, 0x130) == 1.0 && F<int64_t>(mp, 0x148) == 4);
    mpg123_delete_pars(mp); mpg123_delete_pars(nullptr);

    CHECK(INT123_frame_outbuffer(fr) == 0);
    CHECK(F<int64_t>(fr, 0xb470) == 0x48000 && F<int32_t>(fr, 0xb490) == 1);
    void* buf = F<void*>(fr, 0xb458);
    CHECK(INT123_frame_outbuffer(fr) == 0 && F<void*>(fr, 0xb458) == buf); // reuse
    static unsigned char ext[0x30000];
    CHECK(mpg123_replace_buffer(fr, ext, 0x20000) == -1 && F<int32_t>(fr, 0xb6c8) == 6);
    CHECK(mpg123_replace_buffer(fr, ext, 0x24000) == 0 && F<int32_t>(fr, 0xb490) == 0);
    CHECK(INT123_frame_outbuffer(fr) == 0 && F<void*>(fr, 0xb458) != ext);

    CHECK(INT123_frame_buffers(fr) == 0);
    CHECK(F<int32_t>(fr, 0x4858) == 0x220f && F<int32_t>(fr, 0x4868) == 0x1100);
    CHECK(F<uintptr_t>(fr, 0x4818) - F<uintptr_t>(fr, 0x4810) == 544);
    CHECK(F<uintptr_t>(fr, 0x4848) - F<uintptr_t>(fr, 0x4810) == 0x1980);
    CHECK(F<uintptr_t>(fr, 0xb7f8) - F<uintptr_t>(fr, 0xb7f0) == 512);
    F<int32_t>(fr, 0x93d8) = 10;
    CHECK(INT123_frame_buffers(fr) == 0 && F<int32_t>(fr, 0x4858) == 0x880f);
    F<int32_t>(fr, 0x93d8) = 1;

    unsigned char toc[100]; for (int i = 0; i < 100; i++) toc[i] = (unsigned char)i;
    CHECK(INT123_frame_fill_toc(fr, toc) == 1);
    CHECK(F<unsigned char*>(fr, 0x9498)[50] == 50);

    // info: MPEG1 layer3, 44100, stereo, bitrate idx 9 -> 128
    F<int32_t>(fr, 0x9424) = 0; F<int32_t>(fr, 0x9428) = 0; F<int32_t>(fr, 0x9434) = 3;
    F<int32_t>(fr, 0x9448) = 0; F<int32_t>(fr, 0x9454) = 0; F<int32_t>(fr, 0x9444) = 9;
    F<int32_t>(fr, 0x9468) = 100; F<int32_t>(fr, 0x9440) = 1; F<int32_t>(fr, 0x9450) = 1;
    L23MpgInfo info{}; CHECK(mpg123_info(fr, &info) == 0);
    CHECK(info.version == 0 && info.layer == 3 && info.rate == 44100 && info.bitrate == 128);
    CHECK(info.framesize == 104 && info.flags == 5);
    CHECK(mpg123_info(nullptr, &info) == -1 && mpg123_info(fr, nullptr) == -1);
    CHECK(F<int32_t>(fr, 0xb6c8) == 0x11);

    // index_find: seekbuffer flag = pars byte b581 bit1
    int64_t fo = -1;
    CHECK(INT123_frame_index_find(fr, 5000, &fo) == 0 && fo == 0);
    F<unsigned char>(fr, 0xb581) |= 2;
    F<int64_t>(fr, 0x94f8) = 10000; F<int64_t>(fr, 0xb4d0) = 25600;
    CHECK(INT123_frame_index_find(fr, 5000, &fo) == 50 * 100 && fo == 5000);
    CHECK(F<int16_t>(fr, 0x9490) == 0x100);
    std::free(F<void*>(fr, 0x9498)); F<void*>(fr, 0x9498) = nullptr;
    F<double>(fr, 0x9508) = 100.0; F<int64_t>(fr, 0x9488) = 7;
    CHECK(INT123_frame_index_find(fr, 10, &fo) == 1007 && fo == 10);

    // sample math, layer3 MPEG1 spf=1152
    F<int32_t>(fr, 0x942c) = 0;
    CHECK(INT123_frame_ins2outs(fr, 100) == 100);
    CHECK(INT123_frame_outs(fr, 2) == 2304);
    CHECK(INT123_frame_expect_outsamples(fr) == 1152);
    CHECK(INT123_frame_offset(fr, 2304) == 2);
    F<int32_t>(fr, 0x942c) = 1;
    CHECK(INT123_frame_outs(fr, 2) == 1152 && INT123_frame_ins2outs(fr, 101) == 50);
    F<int32_t>(fr, 0x942c) = 3; F<int64_t>(fr, 0x91d0) = 0x4000; // ratio 0.5
    CHECK(INT123_frame_outs(fr, 2) == 1153); // seed 0x4000 rounding quirk
    CHECK(INT123_frame_ins2outs(fr, 2304) == 1153);
    CHECK(INT123_frame_offset(fr, 1152) == 1);
    F<int64_t>(fr, 0x91c0) = 0x4000;
    CHECK(INT123_frame_expect_outsamples(fr) == 577);
    F<int32_t>(fr, 0x942c) = 7;
    CHECK(INT123_frame_outs(fr, 2) == 0 && INT123_frame_ins2outs(fr, 9) == 0);

    F<int32_t>(fr, 0x942c) = 0; F<int64_t>(fr, 0xb6c0) = 4;
    INT123_frame_set_frameseek(fr, 100);
    CHECK(F<int64_t>(fr, 0xb4a8) == 100 && F<int64_t>(fr, 0xb4b8) == 95); // layer3 skip+1
    INT123_frame_set_seek(fr, 11520);
    CHECK(F<int64_t>(fr, 0xb4a8) == 10 && F<int64_t>(fr, 0xb4b8) == 5 && F<int32_t>(fr, 0x9520) == 0);

    // frame_skip layer3 copies 0x200
    static unsigned char srcb[0x400], dstb[0x400];
    std::memset(srcb, 0x5a, sizeof srcb);
    F<unsigned char*>(fr, 0xb430) = srcb; F<int32_t>(fr, 0x9518) = 0x200;
    F<unsigned char*>(fr, 0xb428) = dstb; F<int32_t>(fr, 0x951c) = 0x200;
    F<int32_t>(fr, 0x94b0) = 9;
    INT123_frame_skip(fr);
    CHECK(dstb[0] == 0x5a && dstb[0x1ff] == 0x5a && F<int32_t>(fr, 0x94b0) == 0);
    CHECK(F<unsigned char*>(fr, 0x94b8) == dstb);

    // volume / RVA
    F<int32_t>(fr, 0xb594) = 0; F<int32_t>(fr, 0xb6cc) = 0;
    CHECK(mpg123_volume(fr, 0.5) == 0 && F<double>(fr, 0x94d8) == 0.5);
    CHECK(mpg123_volume_change(fr, -2.0) == 0 && F<double>(fr, 0xb6a8) == 0.0);
    CHECK(mpg123_volume(nullptr, 1) == -1 && mpg123_volume_change(nullptr, 1) == -1);
    F<int32_t>(fr, 0xb594) = 1; F<int32_t>(fr, 0x94e0) = 0;
    F<float>(fr, 0x94e8) = 20.0f; F<float>(fr, 0x94f0) = 0.01f;
    mpg123_volume(fr, 1.0);
    CHECK(std::fabs(F<double>(fr, 0x94d8) - 10.0) < 1e-9);
    F<float>(fr, 0x94f0) = 0.5f; // peak clamp: really = 1/0.5 = 2
    INT123_do_rva(fr);
    CHECK(F<double>(fr, 0x94d8) == 2.0);
    double base, really, db;
    CHECK(mpg123_getvolume(fr, &base, &really, &db) == 0);
    CHECK(base == 1.0 && really == 2.0 && db == 20.0);
    CHECK(mpg123_getvolume(nullptr, &base, &really, &db) == -1);

    // synth mono/m2s all 24 variants via fake stereo synth
    unsigned char out[8192];
    auto run_mono = [&](auto fn, int off, void* fake, int n, int elem) {
        std::memset(out, 0, sizeof out);
        F<unsigned char*>(fr, 0xb458) = out; F<int64_t>(fr, 0xb468) = 0;
        set_synth(fr, off, fake); fn(nullptr, fr);
        CHECK(last_outchan == 0 && F<int64_t>(fr, 0xb468) == n * elem);
        CHECK(F<unsigned char*>(fr, 0xb458) == out);
    };
    auto run_m2s = [&](auto fn, int off, void* fake, int n, int elem) {
        std::memset(out, 0, sizeof out);
        F<unsigned char*>(fr, 0xb458) = out; F<int64_t>(fr, 0xb468) = 0;
        set_synth(fr, off, fake); fn(nullptr, fr);
        CHECK(last_outchan == 1 && F<int64_t>(fr, 0xb468) == 2 * n * elem);
    };
    run_mono(INT123_synth_1to1_mono, 0x91d8, (void*)fake_synth<int16_t,32>, 32, 2);
    CHECK(reinterpret_cast<int16_t*>(out)[1] == 3 && reinterpret_cast<int16_t*>(out)[31] == 63);
    run_m2s(INT123_synth_1to1_m2s, 0x91d8, (void*)fake_synth<int16_t,32>, 32, 2);
    CHECK(reinterpret_cast<int16_t*>(out)[0] == 1 && reinterpret_cast<int16_t*>(out)[1] == 1);
    CHECK(reinterpret_cast<int16_t*>(out)[62] == 63 && reinterpret_cast<int16_t*>(out)[63] == 63);
    run_mono(INT123_synth_2to1_mono, 0x91f8, (void*)fake_synth<int16_t,16>, 16, 2);
    run_m2s(INT123_synth_2to1_m2s, 0x91f8, (void*)fake_synth<int16_t,16>, 16, 2);
    run_mono(INT123_synth_4to1_mono, 0x9218, (void*)fake_synth<int16_t,8>, 8, 2);
    run_m2s(INT123_synth_4to1_m2s, 0x9218, (void*)fake_synth<int16_t,8>, 8, 2);
    run_mono(INT123_synth_1to1_8bit_mono, 0x91e0, (void*)fake_synth<unsigned char,32>, 32, 1);
    CHECK(out[1] == 3);
    run_m2s(INT123_synth_1to1_8bit_m2s, 0x91e0, (void*)fake_synth<unsigned char,32>, 32, 1);
    CHECK(out[0] == 1 && out[1] == 1 && out[63] == 63);
    run_mono(INT123_synth_2to1_8bit_mono, 0x9200, (void*)fake_synth<unsigned char,16>, 16, 1);
    run_m2s(INT123_synth_2to1_8bit_m2s, 0x9200, (void*)fake_synth<unsigned char,16>, 16, 1);
    run_mono(INT123_synth_4to1_8bit_mono, 0x9220, (void*)fake_synth<unsigned char,8>, 8, 1);
    run_m2s(INT123_synth_4to1_8bit_m2s, 0x9220, (void*)fake_synth<unsigned char,8>, 8, 1);
    run_mono(INT123_synth_1to1_real_mono, 0x91e8, (void*)fake_synth<double,32>, 32, 8);
    CHECK(reinterpret_cast<double*>(out)[1] == 3.0);
    run_m2s(INT123_synth_1to1_real_m2s, 0x91e8, (void*)fake_synth<double,32>, 32, 8);
    CHECK(reinterpret_cast<double*>(out)[1] == 1.0 && reinterpret_cast<double*>(out)[63] == 63.0);
    run_mono(INT123_synth_2to1_real_mono, 0x9208, (void*)fake_synth<double,16>, 16, 8);
    run_m2s(INT123_synth_2to1_real_m2s, 0x9208, (void*)fake_synth<double,16>, 16, 8);
    run_mono(INT123_synth_4to1_real_mono, 0x9228, (void*)fake_synth<double,8>, 8, 8);
    run_m2s(INT123_synth_4to1_real_m2s, 0x9228, (void*)fake_synth<double,8>, 8, 8);
    run_mono(INT123_synth_1to1_s32_mono, 0x91f0, (void*)fake_synth<int32_t,32>, 32, 4);
    CHECK(reinterpret_cast<int32_t*>(out)[1] == 3);
    run_m2s(INT123_synth_1to1_s32_m2s, 0x91f0, (void*)fake_synth<int32_t,32>, 32, 4);
    CHECK(reinterpret_cast<int32_t*>(out)[1] == 1);
    run_mono(INT123_synth_2to1_s32_mono, 0x9210, (void*)fake_synth<int32_t,16>, 16, 4);
    run_m2s(INT123_synth_2to1_s32_m2s, 0x9210, (void*)fake_synth<int32_t,16>, 16, 4);
    run_mono(INT123_synth_4to1_s32_mono, 0x9230, (void*)fake_synth<int32_t,8>, 8, 4);
    run_m2s(INT123_synth_4to1_s32_m2s, 0x9230, (void*)fake_synth<int32_t,8>, 8, 4);
    CHECK(synth_calls == 24);

    // reset/exit paths
    F<int32_t>(fr, 0xb490) = 0; F<void*>(fr, 0xb458) = nullptr;
    CHECK(INT123_frame_reset(fr) == 0);
    CHECK(F<void*>(fr, 0xb428) == fr->raw + 0xa4a4 && F<int64_t>(fr, 0xb468) == 0);
    CHECK(INT123_frame_buffers_reset(fr) == 0);
    frame_fixed_reset(fr);
    static int cleanup_calls = 0;
    F<void*>(fr, 0xb810) = fr;
    F<void*>(fr, 0xb818) = (void*)+[](void*) { cleanup_calls++; };
    INT123_frame_exit(fr);
    CHECK(cleanup_calls == 1 && F<void*>(fr, 0xb810) == nullptr && F<void*>(fr, 0x4850) == nullptr);
    std::free(fr);
    std::printf(fails ? "FAILED %d\n" : "ALL OK\n", fails);
    return fails ? 1 : 0;
}
