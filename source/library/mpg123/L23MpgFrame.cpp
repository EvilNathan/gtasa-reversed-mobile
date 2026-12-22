// L23_mpg123 frame.c + synth_mono.h. Logic/quirks from disassembly of
// libGTASA.so ab39a4ce...355; upstream mpg123 1.13.3 only as logic reference.
// Shortcut berkomentar: fprintf debug paths (verbose/bad-value) omitted,
// return values and state writes preserved exactly.
#include "L23MpgFrame.h"
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace {
template <typename T> T& F(void* base, int off) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + off);
}
template <typename T> T Fv(const void* base, int off) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + off);
}
// Key offsets (TERAMATI): outbuffer b458, outbytes b468, outsize b470,
// owned b490, pars b578 (0x150), err b6c8, lsf 9424, mpeg25 9428,
// down_sample 942c, layer 9434, synth fn-ptrs 91d8..9230.
void reset_eq(L23MpgHandle* fr) {
    F<int32_t>(fr, 0x4878) = 0;
    for (int i = 0; i < 64; i++) F<double>(fr, 0x4880 + i * 8) = 1.0;
}
void default_pars(unsigned char* p) { // p = pars base; shared init/new
    F<int32_t>(p, 0) = 0;
    std::memset(p + 8, 0, 0x30);
    F<int64_t>(p, 0x128) = 0;
    F<double>(p, 0x130) = 1.0;
    F<int64_t>(p, 0x138) = 0x400;
    F<int64_t>(p, 0x148) = 4;
    mpg123_fmt_all(reinterpret_cast<L23MpgPars*>(p));
}
int64_t spf(L23MpgHandle* fr) { // samples per frame, inlined everywhere
    int32_t layer = Fv<int32_t>(fr, 0x9434);
    if (layer == 1) return 0x180;
    if (layer == 2) return 0x480;
    if (Fv<int32_t>(fr, 0x9424) != 0) return 0x240;
    return Fv<int32_t>(fr, 0x9428) != 0 ? 0x240 : 0x480;
}
// down_sample==3 fixed-point ratio walk (accumulator seed 0x4000, ratio
// int64 at 91d0, rounding floor: ((acc<0?acc+0x7fff:acc)&~0x7fff)>>15,
// batch65 csel lt TERAMATI 0x2d1c50/0x2d1d7c).
int64_t ratio_step(int64_t& acc, int64_t ratio, int64_t chunk) {
    acc += chunk * ratio;
    int64_t out = ((acc < 0 ? acc + 0x7fff : acc) & ~int64_t(0x7fff)) >> 15;
    acc -= out << 15;
    return out;
}
int64_t seek_skip(L23MpgHandle* fr) { // tail of set_frameseek/set_seek
    int32_t layer = Fv<int32_t>(fr, 0x9434);
    int64_t x9 = Fv<int64_t>(fr, 0xb6c0); // pars+0x148 (INFERENSI frame_skip)
    x9 = (layer == 3 && x9 >= 1) ? x9 + 1 : 1;
    return (x9 > 2 && layer != 3) ? 2 : x9;
}
int rva_index(L23MpgHandle* fr, int32_t mode) {
    if (mode == 2) return Fv<int32_t>(fr, 0x94e4) != -1 ? 1 : 0;
    return 0;
}
} // namespace

extern "C" void INT123_frame_init(L23MpgHandle* fr) { INT123_frame_init_par(fr, nullptr); }

extern "C" void INT123_frame_init_par(L23MpgHandle* fr, L23MpgPars* mp) {
    F<int32_t>(fr, 0xb490) = 0;
    F<void*>(fr, 0xb458) = nullptr;
    F<void*>(fr, 0x4850) = nullptr;
    F<int32_t>(fr, 0x4858) = 0;
    F<void*>(fr, 0x4860) = nullptr;
    F<int32_t>(fr, 0x4868) = 0;
    F<void*>(fr, 0x4aa8) = nullptr;
    F<void*>(fr, 0xb7e8) = nullptr;
    F<void*>(fr, 0x9498) = nullptr;
    F<int32_t>(fr, 0x93d8) = 1;
    F<int32_t>(fr, 0x93dc) = 1;
    F<int64_t>(fr, 0x91c0) = 0x4000;
    F<int64_t>(fr, 0x91c8) = 0x4000;
    F<int64_t>(fr, 0x91d0) = 0x8000;
    reset_eq(fr);
    F<unsigned char>(fr, 0xb768) = 0;
    F<int32_t>(fr, 0xb478) = 0;
    F<int64_t>(fr, 0xb488) = 0;
    F<int32_t>(fr, 0xb480) = 0;
    F<int64_t>(fr, 0xb4e8) = 0;
    F<int64_t>(fr, 0xb528) = 0;
    F<int64_t>(fr, 0xb518) = 0;
    F<int64_t>(fr, 0xb508) = 0;
    std::memset(fr->raw + 0xb770, 0, 0x68);
    F<int64_t>(fr, 0xb810) = 0;
    F<int64_t>(fr, 0xb818) = 0;
    F<int64_t>(fr, 0xb6c8) = int64_t(1) << 32; // err=0, next int=1 (TERAMATI)
    if (mp) std::memcpy(fr->raw + 0xb578, mp, 0x150);
    else default_pars(fr->raw + 0xb578);
    F<int32_t>(fr, 0x942c) = 0;
    // Batch47: jsbound (0x9414) dinolkan di handle baru.
    // Batch45/46 mh-pre sesudah get_next_frame layer1:
    // orig jsbound=0, rev 32 warisan blok malloc handle
    // layer2 sebelumnya yang ter-free (passthrough
    // recorder di luar claim); do_layer1 memakai jsbound
    // lokal dan tidak membaca field ini, do_layer2
    // menimpanya. Tanpa penolan, nilai field tak tentu.
    F<int32_t>(fr, 0x9414) = 0;
    frame_fixed_reset(fr);
    F<int64_t>(fr, 0x93f0) = 0;
    F<int64_t>(fr, 0x9400) = 0;
    F<int64_t>(fr, 0x9408) = 0;
}

extern "C" int mpg123_reset_eq(L23MpgHandle* fr) { reset_eq(fr); return 0; }

extern "C" void frame_fixed_reset(L23MpgHandle* fr) {
    if (void* p = Fv<void*>(fr, 0xb7d0)) std::free(p);
    static const unsigned char zero_tab[16] = {}; // rodata 0x85d718 all zero
    F<const void*>(fr, 0xb4c8) = zero_tab;
    F<int64_t>(fr, 0xb7d8) = 0;
    F<int64_t>(fr, 0xb7e0) = 0;
    F<void*>(fr, 0xb7d0) = nullptr;
    F<int32_t>(fr, 0xb4f0) = 0;
    F<int64_t>(fr, 0xb568) = 0; F<int64_t>(fr, 0xb570) = 0;
    F<int64_t>(fr, 0xb558) = 0; F<int64_t>(fr, 0xb560) = 0;
    F<int64_t>(fr, 0xb548) = 0; F<int64_t>(fr, 0xb550) = 0;
    F<int64_t>(fr, 0xb4a0) = 0;
    F<int32_t>(fr, 0xb6e0) = 0;
    F<int64_t>(fr, 0xb498) = 0x24000;
    F<int64_t>(fr, 0x9480) = -1;
    F<int64_t>(fr, 0x9478) = -1;
    F<int16_t>(fr, 0x9490) = 1;
    F<int64_t>(fr, 0x9488) = 0;
    F<int64_t>(fr, 0xb6d8) = 0;
    F<int32_t>(fr, 0x9470) = 0;
    F<int64_t>(fr, 0x94f8) = 0;
    F<int32_t>(fr, 0xb450) = 0;
    F<int64_t>(fr, 0xb440) = 0; F<int64_t>(fr, 0xb448) = 0;
    F<int64_t>(fr, 0x9500) = -1;
    F<int64_t>(fr, 0x9468) = 0;
    F<int64_t>(fr, 0x9508) = 0; F<int64_t>(fr, 0x9510) = 0;
    F<double>(fr, 0x94d8) = -1.0; // lastscale
    // Batch48 INFERENSI: maxoutburst (0x94d0) juga -1.
    // make_decode_tables memakai p_outscale hanya bila
    // maxoutburst<0; tanpa ini handle baru (calloc/malloc
    // bersih) maxoutburst=0 -> decwin semua nol -> output
    // synth nol/clip 0 (simulasi host rev L1/L3, A/B batch47
    // do_layer1 orig rc=183 rev rc=0).
    F<double>(fr, 0x94d0) = -1.0; // maxoutburst
    F<int32_t>(fr, 0x94e0) = -1;
    F<int32_t>(fr, 0x94e4) = -1;
    F<int32_t>(fr, 0x9518) = 0;
    F<int64_t>(fr, 0xb4a8) = 0;
    F<int64_t>(fr, 0x94f0) = 0;
    F<int64_t>(fr, 0x94e8) = 0;
    F<int64_t>(fr, 0xb4b8) = -Fv<int64_t>(fr, 0xb6c0);
    F<int64_t>(fr, 0xb4b0) = -1;
    F<int64_t>(fr, 0) = 1;
    F<int32_t>(fr, 0x485c) = 1;
    INT123_exit_id3(fr);
    F<unsigned char>(fr, 0xb768) = 0;
    std::memset(fr->raw + 0xb770, 0, 0x60);
    if (void* p = Fv<void*>(fr, 0xb7d0)) std::free(p); // dead: zeroed above (quirk)
    F<int32_t>(fr, 0x4aa4) = 0;
    F<int32_t>(fr, 0x9440) = 0;
    F<int64_t>(fr, 0xb7d8) = 0;
    F<int64_t>(fr, 0xb7e0) = 0;
    F<void*>(fr, 0xb7d0) = nullptr;
    F<int64_t>(fr, 0x94a8) = -1;
}

extern "C" L23MpgPars* mpg123_new_pars(int* error) {
    auto* mp = static_cast<L23MpgPars*>(std::malloc(0x150));
    if (mp) {
        default_pars(mp->raw);
        if (error) *error = 0;
    } else if (error) *error = 7;
    return mp;
}
extern "C" void mpg123_delete_pars(L23MpgPars* mp) { if (mp) std::free(mp); }

extern "C" int INT123_frame_outbuffer(L23MpgHandle* fr) {
    const int64_t need = 0x48000;
    void* buf = Fv<void*>(fr, 0xb458);
    if (Fv<int32_t>(fr, 0xb490) != 0 && buf) {
        if (Fv<int64_t>(fr, 0xb470) == need) { F<int64_t>(fr, 0xb470) = need; goto ok; }
        std::free(buf);
        F<void*>(fr, 0xb458) = nullptr;
    } else if (Fv<int32_t>(fr, 0xb490) == 0) {
        F<void*>(fr, 0xb458) = nullptr;
    }
    F<int64_t>(fr, 0xb470) = need;
    buf = std::malloc(need);
    F<void*>(fr, 0xb458) = buf;
    if (!buf) { F<int32_t>(fr, 0xb6c8) = 7; return -1; }
ok:
    F<int32_t>(fr, 0xb490) = 1;
    F<int64_t>(fr, 0xb468) = 0;
    return 0;
}

extern "C" int mpg123_replace_buffer(L23MpgHandle* fr, unsigned char* buf, int64_t size) {
    if (!buf || (uint64_t(size) >> 14) <= 8) { F<int32_t>(fr, 0xb6c8) = 6; return -1; }
    if (Fv<int32_t>(fr, 0xb490) != 0 && Fv<void*>(fr, 0xb458))
        std::free(Fv<void*>(fr, 0xb458));
    F<int32_t>(fr, 0xb490) = 0;
    F<unsigned char*>(fr, 0xb458) = buf;
    F<int64_t>(fr, 0xb470) = size;
    F<int64_t>(fr, 0xb468) = 0;
    return 0;
}

extern "C" int INT123_frame_buffers(L23MpgHandle* fr) {
    static const int32_t tab[6] = {4352, 4352, 0, 4352, 0, 34816}; // rodata 0x71cdc0
    uint32_t idx = uint32_t(Fv<int32_t>(fr, 0x93d8) - 5);
    int32_t bs = idx <= 5 ? tab[idx] : 0;
    if (uint32_t(bs) <= 0x2200) bs = 0x2200;
    bs |= 0xf;
    void* raw = Fv<void*>(fr, 0x4850);
    if (raw && Fv<int32_t>(fr, 0x4858) != bs) { std::free(raw); raw = nullptr; F<void*>(fr, 0x4850) = nullptr; }
    if (!raw) {
        raw = std::malloc(bs);
        F<void*>(fr, 0x4850) = raw;
        if (!raw) return -1;
    }
    F<int32_t>(fr, 0x4858) = bs;
    uintptr_t al = (reinterpret_cast<uintptr_t>(raw) + 0xf) & ~uintptr_t(0xf);
    // Pointer offsets from rodata 0x71a270/0x71a280 (TERAMATI).
    F<uintptr_t>(fr, 0x4810) = al;
    F<uintptr_t>(fr, 0x4818) = al + 544;
    F<uintptr_t>(fr, 0x4820) = al + 1088;
    F<uintptr_t>(fr, 0x4828) = al + 0x660;
    F<uintptr_t>(fr, 0x4830) = al;
    F<uintptr_t>(fr, 0x4838) = al + 2176;
    F<uintptr_t>(fr, 0x4840) = al + 4352;
    F<uintptr_t>(fr, 0x4848) = al + 0x1980;
    void* raw2 = Fv<void*>(fr, 0x4860);
    if (raw2 && Fv<int32_t>(fr, 0x4868) != 0x1100) { std::free(raw2); raw2 = nullptr; F<void*>(fr, 0x4860) = nullptr; }
    if (!raw2) {
        raw2 = std::malloc(0x1100);
        F<void*>(fr, 0x4860) = raw2;
        if (!raw2) return -1;
    }
    F<int32_t>(fr, 0x4868) = 0x1100;
    F<void*>(fr, 0x4870) = raw2;
    if (!Fv<void*>(fr, 0xb7e8)) {
        void* raw3 = std::malloc(0x523f);
        F<void*>(fr, 0xb7e8) = raw3;
        if (!raw3) return -1;
        uintptr_t al3 = (reinterpret_cast<uintptr_t>(raw3) + 0x3f) & ~uintptr_t(0x3f);
        F<uintptr_t>(fr, 0xb7f0) = al3;
        F<uintptr_t>(fr, 0xb7f8) = al3 + 512;
        F<uintptr_t>(fr, 0xb800) = al3 + 2560;
        F<uintptr_t>(fr, 0xb808) = al3 + 0x2e00;
    }
    std::memset(raw, 0, bs);
    return 0;
}

extern "C" int INT123_frame_buffers_reset(L23MpgHandle* fr) {
    F<int64_t>(fr, 0xb468) = 0;
    F<int32_t>(fr, 0xb438) = 0;
    F<void*>(fr, 0xb428) = fr->raw + 0xa4a4;
    F<void*>(fr, 0xb430) = fr->raw + 0xa4a4;
    F<int32_t>(fr, 0x9520) = 0;
    std::memset(Fv<void*>(fr, 0x4850), 0, Fv<int32_t>(fr, 0x4858));
    std::memset(fr->raw + 0x9524, 0, 0x1f00);
    F<int16_t>(fr, 0x4aa0) = 0;
    F<int64_t>(fr, 0x4a80) = 0; F<int64_t>(fr, 0x4a88) = 0;
    F<int64_t>(fr, 0x4a98) = 0; F<int64_t>(fr, 0x4a90) = 0;
    std::memset(fr->raw + 8, 0, 0x4808);
    return 0;
}

extern "C" int INT123_frame_fill_toc(L23MpgHandle* fr, const unsigned char* toc) {
    void* dst = Fv<void*>(fr, 0x9498);
    if (!dst) {
        dst = std::malloc(100);
        F<void*>(fr, 0x9498) = dst;
        if (!dst) return 0;
    }
    std::memcpy(dst, toc, 100);
    return 1;
}

extern "C" int INT123_frame_reset(L23MpgHandle* fr) {
    INT123_frame_buffers_reset(fr); // inlined in binary
    frame_fixed_reset(fr);
    if (void* toc = Fv<void*>(fr, 0x9498)) { std::free(toc); F<void*>(fr, 0x9498) = nullptr; }
    return 0;
}

extern "C" void INT123_frame_exit(L23MpgHandle* fr) {
    if (Fv<int32_t>(fr, 0xb490) != 0 && Fv<void*>(fr, 0xb458)) std::free(Fv<void*>(fr, 0xb458));
    F<void*>(fr, 0xb458) = nullptr;
    if (void* p = Fv<void*>(fr, 0x4850)) std::free(p);
    F<void*>(fr, 0x4850) = nullptr; F<int32_t>(fr, 0x4858) = 0;
    if (void* p = Fv<void*>(fr, 0x4860)) std::free(p);
    F<void*>(fr, 0x4860) = nullptr; F<int32_t>(fr, 0x4868) = 0;
    if (void* p = Fv<void*>(fr, 0x4aa8)) std::free(p);
    F<void*>(fr, 0x4aa8) = nullptr;
    if (void* p = Fv<void*>(fr, 0xb7e8)) std::free(p);
    if (void* p = Fv<void*>(fr, 0x9498)) { std::free(p); F<void*>(fr, 0x9498) = nullptr; }
    INT123_exit_id3(fr);
    if (void* p = Fv<void*>(fr, 0xb7d0)) std::free(p);
    F<void*>(fr, 0xb7d0) = nullptr;
    using Cleanup = void (*)(void*);
    if (auto fn = Fv<Cleanup>(fr, 0xb818)) {
        fn(Fv<void*>(fr, 0xb810));
        F<void*>(fr, 0xb810) = nullptr;
    }
}

extern "C" int mpg123_info(L23MpgHandle* fr, L23MpgInfo* info) {
    if (!fr) return -1;
    if (!info) { F<int32_t>(fr, 0xb6c8) = 0x11; return -1; }
    // tabsel_123 + freqs read from rodata (TERAMATI).
    static const int32_t tabsel[2][3][16] = {
        {{0,32,64,96,128,160,192,224,256,288,320,352,384,416,448,0},
         {0,32,48,56,64,80,96,112,128,160,192,224,256,320,384,0},
         {0,32,40,48,56,64,80,96,112,128,160,192,224,256,320,0}},
        {{0,32,48,56,64,80,96,112,128,144,160,176,192,224,256,0},
         {0,8,16,24,32,40,48,56,64,80,96,112,128,144,160,0},
         {0,8,16,24,32,40,48,56,64,80,96,112,128,144,160,0}}};
    static const int64_t freqs[9] = {44100,48000,32000,22050,24000,16000,11025,12000,8000};
    info->version = Fv<int32_t>(fr, 0x9428) != 0 ? 2 : (Fv<int32_t>(fr, 0x9424) != 0 ? 1 : 0);
    info->layer = Fv<int32_t>(fr, 0x9434);
    info->rate = freqs[Fv<int32_t>(fr, 0x9448)];
    int32_t mode = Fv<int32_t>(fr, 0x9454);
    if (uint32_t(mode) <= 3) info->mode = mode; // else: debug only, field untouched
    info->mode_ext = Fv<int32_t>(fr, 0x9458);
    info->framesize = Fv<int32_t>(fr, 0x9468) + 4;
    info->flags = 0;
    int32_t fl = Fv<int32_t>(fr, 0x9440) != 0 ? 1 : 0;
    if (Fv<int32_t>(fr, 0x945c) != 0) fl |= 2;
    if (Fv<int32_t>(fr, 0x9450) != 0) fl |= 4;
    if (Fv<int32_t>(fr, 0x9460) != 0) fl |= 8;
    info->flags = fl;
    info->emphasis = Fv<int32_t>(fr, 0x9464);
    info->bitrate = tabsel[Fv<int32_t>(fr, 0x9424)][info->layer - 1][Fv<int32_t>(fr, 0x9444)];
    info->abr_rate = Fv<int32_t>(fr, 0xb450);
    info->vbr = Fv<int32_t>(fr, 0x9470);
    return 0;
}

extern "C" int64_t INT123_frame_index_find(L23MpgHandle* fr, int64_t offset, int64_t* frame_offset) {
    *frame_offset = 0;
    if (!(Fv<unsigned char>(fr, 0xb581) & 2)) { // pars flags byte1 bit1
        F<int64_t>(fr, 0xb440) = 0; F<int64_t>(fr, 0xb448) = 0;
        return 0;
    }
    unsigned char* toc = Fv<unsigned char*>(fr, 0x9498);
    int64_t filelen = Fv<int64_t>(fr, 0x94f8);
    int64_t index_fill = Fv<int64_t>(fr, 0xb4d0);
    if (toc && filelen >= 1 && index_fill >= 1) {
        double d = double(offset) * 100.0 / double(filelen);
        int32_t idx = int32_t(d);
        idx &= ~(idx >> 31); // bic: negative -> 0 (quirk)
        if (idx >= 99) idx = 99;
        *frame_offset = int64_t(double(idx) / 100.0 * double(filelen));
        F<int16_t>(fr, 0x9490) = 0x100;
        return int64_t(double(toc[idx]) * (1.0 / 256.0) * double(index_fill));
    }
    double mean = Fv<double>(fr, 0x9508);
    if (mean > 0.0) {
        F<int16_t>(fr, 0x9490) = 0x100;
        *frame_offset = offset;
        return int64_t(double(Fv<int64_t>(fr, 0x9488)) + mean * double(offset));
    }
    return 0;
}

extern "C" int64_t INT123_frame_ins2outs(L23MpgHandle* fr, int64_t ins) {
    int32_t ds = Fv<int32_t>(fr, 0x942c);
    if (uint32_t(ds) < 3) return ins >> ds;
    if (ds != 3) return 0; // debug omitted
    if (ins < 1) return 0;
    int64_t chunk = spf(fr), ratio = Fv<int64_t>(fr, 0x91d0), acc = 0x4000, out = 0;
    while (ins > 0) {
        int64_t n = ins > chunk ? chunk : ins;
        out += ratio_step(acc, ratio, n);
        ins -= n;
    }
    return out;
}

extern "C" int64_t INT123_frame_outs(L23MpgHandle* fr, int64_t frames) {
    int32_t ds = Fv<int32_t>(fr, 0x942c);
    if (uint32_t(ds) < 3) return int64_t(uint32_t(spf(fr)) >> ds) * frames;
    if (ds != 3) return 0;
    if (frames < 1) return 0;
    int64_t acc = 0x4000, ratio = Fv<int64_t>(fr, 0x91d0), out = 0;
    for (int64_t i = 0; i < frames; i++) out += ratio_step(acc, ratio, spf(fr));
    return out;
}

extern "C" int64_t INT123_frame_expect_outsamples(L23MpgHandle* fr) {
    int32_t ds = Fv<int32_t>(fr, 0x942c);
    if (uint32_t(ds) < 3) return int64_t(uint32_t(spf(fr)) >> ds);
    if (ds != 3) return 0;
    int32_t acc = Fv<int32_t>(fr, 0x91c0);
    acc += Fv<int32_t>(fr, 0x91d0) * int32_t(spf(fr));
    int32_t out = (acc < 0 ? acc + 0x7fff : acc) & ~0x7fff;
    return out >> 15;
}

extern "C" int64_t INT123_frame_offset(L23MpgHandle* fr, int64_t outsamples) {
    int32_t ds = Fv<int32_t>(fr, 0x942c);
    if (uint32_t(ds) < 3) return outsamples / int64_t(uint32_t(spf(fr)) >> ds);
    if (ds != 3) return 0;
    if (outsamples < 1) return 0;
    int64_t acc = 0x4000, ratio = Fv<int64_t>(fr, 0x91d0), frames = 0;
    for (;;) {
        acc += spf(fr) * ratio;
        int64_t out = ((acc < 0 ? acc + 0x7fff : acc) & ~int64_t(0x7fff)) >> 15;
        outsamples -= out;
        if (outsamples < 0) return frames;
        acc -= out << 15;
        frames++;
    }
}

extern "C" void INT123_frame_set_frameseek(L23MpgHandle* fr, int64_t frame) {
    F<int64_t>(fr, 0xb4a8) = frame;
    F<int64_t>(fr, 0xb4b8) = frame - seek_skip(fr);
}

extern "C" void INT123_frame_skip(L23MpgHandle* fr) {
    if (Fv<int32_t>(fr, 0x9434) != 3) return;
    unsigned char* dst = Fv<unsigned char*>(fr, 0xb428) + Fv<int32_t>(fr, 0x951c) - 0x200;
    F<unsigned char*>(fr, 0x94b8) = dst;
    unsigned char* src = Fv<unsigned char*>(fr, 0xb430) + Fv<int32_t>(fr, 0x9518) - 0x200;
    std::memcpy(dst, src, 0x200);
    F<int32_t>(fr, 0x94b0) = 0;
}

extern "C" void INT123_frame_set_seek(L23MpgHandle* fr, int64_t sample) {
    int32_t ds = Fv<int32_t>(fr, 0x942c);
    int64_t frame = 0, acc = 0x4000;
    bool store_acc = false;
    if (uint32_t(ds) < 3) {
        frame = sample / int64_t(uint32_t(spf(fr)) >> ds);
        F<int64_t>(fr, 0xb4a8) = frame;
    } else if (ds == 3) {
        if (sample <= 0) {
            F<int64_t>(fr, 0xb4a8) = 0;
            store_acc = true;
        } else {
            int64_t ratio = Fv<int64_t>(fr, 0x91d0), left = sample;
            for (;;) { // frame_offset walk
                acc += spf(fr) * ratio;
                int64_t out = ((acc < 0 ? acc + 0x7fff : acc) & ~int64_t(0x7fff)) >> 15;
                left -= out;
                if (left < 0) break;
                acc -= out << 15;
                frame++;
            }
            F<int64_t>(fr, 0xb4a8) = frame;
            if (frame < 1) {
                acc = 0x4000;
            } else { // outs walk to residual accumulator
                acc = 0x4000;
                for (int64_t i = 0; i < frame; i++) ratio_step(acc, ratio, spf(fr));
            }
            store_acc = true;
        }
    } else { // ds > 3: debug omitted, frame=0
        F<int64_t>(fr, 0xb4a8) = 0;
        store_acc = (ds == 3);
    }
    if (store_acc) { F<int64_t>(fr, 0x91c0) = acc; F<int64_t>(fr, 0x91c8) = acc; }
    F<int64_t>(fr, 0xb4b8) = frame - seek_skip(fr);
    F<int32_t>(fr, 0x9520) = 0;
}

extern "C" int mpg123_volume_change(L23MpgHandle* fr, double change) {
    if (!fr) return -1;
    double v = Fv<double>(fr, 0xb6a8) + change;
    F<double>(fr, 0xb6a8) = v >= 0 ? v : 0;
    INT123_do_rva(fr);
    return 0;
}
extern "C" int mpg123_volume(L23MpgHandle* fr, double vol) {
    if (!fr) return -1;
    F<double>(fr, 0xb6a8) = vol >= 0 ? vol : 0;
    INT123_do_rva(fr);
    return 0;
}

extern "C" void INT123_do_rva(L23MpgHandle* fr) {
    int32_t mode = Fv<int32_t>(fr, 0xb594); // pars+0x1c
    double scale = 1.0, peak = -1.0;
    if (mode != 0) {
        int idx = rva_index(fr, mode);
        if (Fv<int32_t>(fr, 0x94e0 + idx * 4) != -1) {
            double gain = Fv<float>(fr, 0x94e8 + idx * 4);
            peak = Fv<float>(fr, 0x94f0 + idx * 4);
            // verbose debug omitted (flags bit5 / pars verbose>=2)
            scale = std::pow(10.0, gain / 20.0);
        }
    }
    double really = scale * Fv<double>(fr, 0xb6a8);
    if (peak * really > 1.0) really = 1.0 / peak; // debug omitted
    if (really != Fv<double>(fr, 0x94d8) || Fv<int32_t>(fr, 0xb6cc) != 0) {
        F<double>(fr, 0x94d8) = really;
        // Batch50 TERAMATI batch49 do_layer1: orig
        // maxoutburst=-1000 lastscale=1000, rev +1000/+1000
        // (decwinmax/outmax/fill sama persis). Jadi inferensi
        // batch48 salah: maxoutburst TIDAK ikut disimpan di
        // sini; tandanya tetap negatif (= pakai p_outscale di
        // make_decode_tables, skala sama karena outscale=1).
        // maxoutburst>=0 hanya dari jalur volume/RVA lain.
        using After = void (*)(L23MpgHandle*);
        if (auto fn = Fv<After>(fr, 0x9408)) fn(fr);
    }
}

extern "C" int mpg123_getvolume(L23MpgHandle* fr, double* base, double* really, double* rva_db) {
    if (!fr) return -1;
    if (base) *base = Fv<double>(fr, 0xb6a8);
    if (really) *really = Fv<double>(fr, 0x94d8);
    double db = 0;
    int32_t mode = Fv<int32_t>(fr, 0xb594);
    if (mode != 0) {
        int idx = rva_index(fr, mode);
        if (Fv<int32_t>(fr, 0x94e0 + idx * 4) != -1)
            db = Fv<float>(fr, 0x94e8 + idx * 4);
    }
    if (rva_db) *rva_db = db;
    return 0;
}

// synth_mono.h: mono = run stereo synth into stack temp, compact every
// other sample; m2s = run with outchan=1, duplicate each sample in place.
namespace {
// Batch48: wrapper mono/m2s mengembalikan clip synth dalam
// (func_synth_mono = int (*)(...) di L25; do_layer1/2/3
// menjumlahkan return synth_mono ke total clip). Model void
// lama membuat total clip sampah pada jalur mono.
using SynthFn = int (*)(const void*, int, L23MpgHandle*, int);
template <typename T, int N, int Off>
int synth_mono(const void* band, L23MpgHandle* fr) {
    T temp[2 * N];
    unsigned char* out = Fv<unsigned char*>(fr, 0xb458);
    int64_t old = Fv<int32_t>(fr, 0xb468); // ldrsw in binary
    F<T*>(fr, 0xb458) = temp;
    F<int64_t>(fr, 0xb468) = 0;
    int clip = Fv<SynthFn>(fr, Off)(band, 0, fr, 0);
    F<unsigned char*>(fr, 0xb458) = out;
    T* dst = reinterpret_cast<T*>(out + old);
    for (int i = 0; i < N; i++) dst[i] = temp[2 * i];
    F<int64_t>(fr, 0xb468) = old + int64_t(N * sizeof(T));
    return clip;
}
template <typename T, int N, int Off>
int synth_m2s(const void* band, L23MpgHandle* fr) {
    unsigned char* out = Fv<unsigned char*>(fr, 0xb458);
    int clip = Fv<SynthFn>(fr, Off)(band, 0, fr, 1);
    T* end = reinterpret_cast<T*>(out + Fv<int64_t>(fr, 0xb468));
    for (int i = 0; i < N; i++) end[-2 * N + 2 * i + 1] = end[-2 * N + 2 * i];
    return clip;
}
} // namespace

#define SYNTH(name, T, N, Off, kind) \
    extern "C" int INT123_synth_##name(const void* band, L23MpgHandle* fr) { return kind<T, N, Off>(band, fr); }
SYNTH(1to1_mono, int16_t, 32, 0x91d8, synth_mono)
SYNTH(1to1_m2s, int16_t, 32, 0x91d8, synth_m2s)
SYNTH(2to1_mono, int16_t, 16, 0x91f8, synth_mono)
SYNTH(2to1_m2s, int16_t, 16, 0x91f8, synth_m2s)
SYNTH(4to1_mono, int16_t, 8, 0x9218, synth_mono)
SYNTH(4to1_m2s, int16_t, 8, 0x9218, synth_m2s)
SYNTH(1to1_8bit_mono, unsigned char, 32, 0x91e0, synth_mono)
SYNTH(1to1_8bit_m2s, unsigned char, 32, 0x91e0, synth_m2s)
SYNTH(2to1_8bit_mono, unsigned char, 16, 0x9200, synth_mono)
SYNTH(2to1_8bit_m2s, unsigned char, 16, 0x9200, synth_m2s)
SYNTH(4to1_8bit_mono, unsigned char, 8, 0x9220, synth_mono)
SYNTH(4to1_8bit_m2s, unsigned char, 8, 0x9220, synth_m2s)
SYNTH(1to1_real_mono, double, 32, 0x91e8, synth_mono)
SYNTH(1to1_real_m2s, double, 32, 0x91e8, synth_m2s)
SYNTH(2to1_real_mono, double, 16, 0x9208, synth_mono)
SYNTH(2to1_real_m2s, double, 16, 0x9208, synth_m2s)
SYNTH(4to1_real_mono, double, 8, 0x9228, synth_mono)
SYNTH(4to1_real_m2s, double, 8, 0x9228, synth_m2s)
SYNTH(1to1_s32_mono, int32_t, 32, 0x91f0, synth_mono)
SYNTH(1to1_s32_m2s, int32_t, 32, 0x91f0, synth_m2s)
SYNTH(2to1_s32_mono, int32_t, 16, 0x9210, synth_mono)
SYNTH(2to1_s32_m2s, int32_t, 16, 0x9210, synth_m2s)
SYNTH(4to1_s32_mono, int32_t, 8, 0x9230, synth_mono)
SYNTH(4to1_s32_m2s, int32_t, 8, 0x9230, synth_m2s)
#undef SYNTH
