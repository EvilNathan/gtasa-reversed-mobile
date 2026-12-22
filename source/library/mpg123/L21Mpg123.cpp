// L21_mpg123 implementasi -- lihat header untuk label & sumber.
// Callee di luar chunk dideklarasikan extern dengan alamat aslinya; stub-nya
// hanya ada di tests/test_lib_l21_mpg123.cpp.
#include "L21Mpg123.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace l21mpg123 {

// ---- extern callee (alamat TERAMATI dari bl di disassembly) ----
extern "C" {
void INT123_init_layer12();                    // 0x2D501C
void INT123_init_layer3();                     // 0x2D6310
void INT123_prepare_decode_tables();           // 0x2DB4E0
void INT123_frame_init_par(Mpg123Handle *, Mpg123Pars *); // 0x2D08D0
void INT123_frame_cpu_opt(Mpg123Handle *, const char *);  // 0x2DB7D8
int INT123_dectype(const char *);              // 0x2DBA20, tak dikenal = 15
int frame_fixed_reset(Mpg123Handle *);         // 0x2D0BD0
void INT123_frame_exit(Mpg123Handle *);        // 0x2D12EC
int INT123_open_stream(Mpg123Handle *, const char *, int); // 0x2DC2B0 (tail b)
int INT123_frame_output_format(Mpg123Handle *);// 0x2CEA1C
int INT123_synth_ntom_set_step(Mpg123Handle *);// 0x2DCF38
int INT123_set_synth_functions(Mpg123Handle *);// 0x2DD104
void INT123_do_rva(Mpg123Handle *);            // 0x2D2490
int postprocess_buffer(Mpg123Handle *);        // 0x2D074C (tail b decode_the_frame)
int INT123_read_frame(Mpg123Handle *);         // 0x2DF8B4
int bc_add(BufferedReader *, const unsigned char *, std::size_t); // 0x2E26C4
void INT123_frame_set_seek(Mpg123Handle *, long); // 0x2D2118
void INT123_id3_link(Mpg123Handle *);          // 0x2D2958
char *INT123_icy2utf8(const char *, int);      // 0x2D26BC
int mpg123_add_substring(Mpg123String *, const char *, std::size_t, std::size_t); // 0x2E2A20
int convert_utf16bom(Mpg123String *, const unsigned char *, std::size_t, int);    // 0x2E9A74
// Tabel reader statis di 0x85D778: [0]=stream, [1]=icy, [2]=feed (TERAMATI
// dari offset +0x00/+0x60/+0xc0 di open_fd/open_feed).
extern Reader INT123_readers[3];               // 0x85D778
}

namespace {

// Flag init global di 0x8B3E38 (TERAMATI adrp+ldrb).
bool g_initialized = false;

// Tabel diangkat keluar fungsi: static lokal di dalam fungsi membuat
// bare-name alias generator ambigu (simbol tabel terdemangle memuat
// nama fungsi), sehingga rev_mpg123_timeframe/enc_from_id3 tak dibuat.
const int kTimeframeSpfTable[4] = {0, 384, 1152, 1152}; // 0x71A750
const int kEncFromId3Table[4] = {2, 6, 7, 1};           // 0x71A760

// freqs[9] di 0x71B3B8 (TERAMATI isi rodata).
const long kFreqs[9] = {44100, 48000, 32000, 22050, 24000, 16000, 11025, 12000, 8000};
// tabsel_123 di 0x71B238: [lsf][lay-1][bitrate_index] kbps (TERAMATI).
const int kTabsel[2][3][16] = {
    {{0,32,64,96,128,160,192,224,256,288,320,352,384,416,448,0},
     {0,32,48,56,64,80,96,112,128,160,192,224,256,320,384,0},
     {0,32,40,48,56,64,80,96,112,128,160,192,224,256,320,0}},
    {{0,32,48,56,64,80,96,112,128,144,160,176,192,224,256,0},
     {0,8,16,24,32,40,48,56,64,80,96,112,128,144,160,0},
     {0,8,16,24,32,40,48,56,64,80,96,112,128,144,160,0}},
};

long clamp_nonneg(long v) { return v < 0 ? 0 : v; } // bic x,x,x asr 63

bool quiet(const Mpg123Handle *mh) { return (mh->p.flags & MPG123_QUIET) != 0; }

// Sampel per frame mentah (tanpa down_sample), pola berulang di banyak fungsi:
// lay1=384, lay2=1152, lay3: lsf/mpeg25 ? 576 : 1152 (TERAMATI).
long spf_raw(const Mpg123Handle *mh) {
    if (mh->lay == 1) return 384;
    if (mh->lay == 2) return 1152;
    if (mh->lsf) return 576;
    return mh->mpeg25 ? 576 : 1152;
}

void bad_down_sample(const Mpg123Handle *mh, int line) {
    // Tanpa cek quiet (TERAMATI: fprintf langsung).
    std::fprintf(stderr,
        "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/frame.c:%i] "
        "error: Bad down_sample (%i) ... should not be possible!!\n",
        line, mh->down_sample);
}

// Jumlah sampel `frames` frame sesudah down_sample/ntom (inlined di
// tell/seek/feedseek/length). down>3: cetak error, hasil 0.
long frame_samples(Mpg123Handle *mh, long frames, int err_line) {
    if (mh->down_sample < 3) {
        return frames * (spf_raw(mh) >> mh->down_sample);
    }
    if (mh->down_sample != 3) {
        bad_down_sample(mh, err_line);
        return 0;
    }
    if (frames < 1) return 0;
    long val = 16384, total = 0;
    const long spf = spf_raw(mh);
    for (long i = 0; i < frames; ++i) {
        val += spf * mh->ntom_step;
        long rounded = (val < 0 ? val + 32767 : val) & ~32767L; // batch65 csel lt TERAMATI 0x2dd970
        total += rounded >> 15;
        val -= rounded;
    }
    return total;
}

// Hitung ulang ntom_val[0..1] sesudah `count` frame (decode_the_frame,
// get_next_frame, do_the_seek). count<=0 -> 16384.
void ntom_recompute(Mpg123Handle *mh, long count) {
    long val = 16384;
    const long spf = spf_raw(mh);
    for (long i = 0; i < count; ++i) {
        val += spf * mh->ntom_step;
        long rounded = (val < 0 ? val + 32767 : val) & ~32767L; // batch65 csel lt TERAMATI 0x2dd970
        val -= rounded;
    }
    mh->ntom_val[0] = val;
    mh->ntom_val[1] = val;
}

// Reset keadaan decoder yang ter-inline di open*/close/replace*/delete
// (TERAMATI urutan persis): tutup reader, nolkan format bila new_format,
// buffer.fill=0, bit reservoir ke tengah bsspace, memset area kerja,
// frame_fixed_reset, bebaskan xing_toc. Mengembalikan nilai frame_fixed_reset
// bila xing_toc kosong (quirk mpg123_close), selain itu 0.
int frame_reset(Mpg123Handle *mh) {
    if (mh->rd && mh->rd->close) mh->rd->close(mh);
    mh->rd = nullptr;
    if (mh->new_format) {
        mh->af.encoding = 0;
        mh->af.rate = 0;
        mh->af.channels = 0;
        mh->new_format = 0;
    }
    mh->buffer.fill = 0;
    mh->bsnum = 0;
    mh->bsbuf = mh->bsspace + 0xf80;   // mh+0xa4a4
    mh->bsbufold = mh->bsspace + 0xf80;
    mh->bitreservoir = 0;
    if (mh->rawbuffs) std::memset(mh->rawbuffs, 0, static_cast<std::size_t>(mh->rawbuffss));
    std::memset(mh->bsspace, 0, 0x1f00);
    std::memset(mh->ssave, 0, sizeof(mh->ssave));
    std::memset(mh->hybrid_block, 0, 0x4808); // hybrid_block+hybrid_blc
    int ret = frame_fixed_reset(mh);
    if (mh->xing_toc) {
        std::free(mh->xing_toc);
        mh->xing_toc = nullptr;
        ret = 0;
    }
    return ret;
}

void free_icy(Mpg123Handle *mh) {
    if (mh->icy.data) std::free(mh->icy.data);
    mh->icy.data = nullptr;
}

// Alokasi buffer keluaran 2*safe_buffer = 0x48000, ter-inline di
// parnew/decoder (TERAMATI). Sukses: own_buffer=1, fill=0, decoder_change=1.
bool alloc_outbuffer(Mpg123Handle *mh) {
    const std::size_t want = 0x48000;
    if (!(mh->own_buffer && mh->buffer.data && mh->buffer.size == want)) {
        if (mh->own_buffer && mh->buffer.data) std::free(mh->buffer.data);
        mh->buffer.data = nullptr;
        mh->buffer.size = want;
        mh->buffer.data = static_cast<unsigned char *>(std::malloc(want));
        if (!mh->buffer.data) return false;
    } else {
        mh->buffer.size = want;
    }
    mh->own_buffer = 1;
    mh->buffer.fill = 0;
    mh->decoder_change = 1;
    return true;
}

// Pastikan ada frame terbaca (pola di seek/scan/getformat/dll).
// Mengembalikan 0 bila siap, atau kode negatif get_next_frame.
int ensure_frame(Mpg123Handle *mh) {
    if (!mh->to_decode && mh->fresh) return get_next_frame(mh);
    return 0;
}

} // namespace

std::size_t mpg123_safe_buffer() { return 0x24000; } // mov 0x4000|2<<16

int mpg123_init() {
    if (!g_initialized) {
        INT123_init_layer12();
        INT123_init_layer3();
        INT123_prepare_decode_tables();
        g_initialized = true;
    }
    return MPG123_OK;
}

void mpg123_exit() {} // ret kosong (TERAMATI)

Mpg123Handle *mpg123_new(const char *decoder, int *error) {
    return mpg123_parnew(nullptr, decoder, error);
}

Mpg123Handle *mpg123_parnew(Mpg123Pars *pars, const char *decoder, int *error) {
    int err = MPG123_OK;
    Mpg123Handle *mh = nullptr;
    if (!g_initialized) {
        err = MPG123_NOT_INITIALIZED;
    } else {
        mh = static_cast<Mpg123Handle *>(std::malloc(sizeof(Mpg123Handle)));
        if (!mh) {
            err = MPG123_OUT_OF_MEM; // w8=0 -> csel 7
        } else {
            INT123_frame_init_par(mh, pars);
            INT123_frame_cpu_opt(mh, decoder);
            if (!alloc_outbuffer(mh)) {
                mh->err = MPG123_OUT_OF_MEM;
                INT123_frame_exit(mh);
                std::free(mh);
                mh = nullptr;
                err = MPG123_NO_BUFFERS; // 0xb TERAMATI
            }
        }
    }
    if (error) *error = err;
    return mh;
}

int mpg123_decoder(Mpg123Handle *mh, const char *decoder) {
    int type = INT123_dectype(decoder);
    if (!mh) return MPG123_ERR;
    if (type == 15) { // tak dikenal
        mh->err = MPG123_BAD_DECODER;
        return MPG123_ERR;
    }
    if (type == mh->cpu_type) return MPG123_OK;
    INT123_frame_cpu_opt(mh, decoder);
    if (!alloc_outbuffer(mh)) {
        mh->err = MPG123_NO_BUFFERS;
        INT123_frame_exit(mh);
        return MPG123_ERR;
    }
    return MPG123_OK;
}

int mpg123_par(Mpg123Pars *pars, int type, long value, double fvalue) {
    if (!pars) return MPG123_BAD_PARS;
    switch (type) {
    case MPG123_VERBOSE: pars->verbose = static_cast<int>(value); return MPG123_OK;
    case MPG123_FLAGS:
        if (value & MPG123_GAPLESS) return MPG123_NO_GAPLESS;
        pars->flags = value; return MPG123_OK;
    case MPG123_ADD_FLAGS:
        if (value & MPG123_GAPLESS) return MPG123_NO_GAPLESS;
        pars->flags |= value; return MPG123_OK;
    case MPG123_FORCE_RATE:
        if (value > 96000) return MPG123_BAD_RATE;
        pars->force_rate = clamp_nonneg(value); return MPG123_OK;
    case MPG123_DOWN_SAMPLE:
        if (static_cast<unsigned long>(value) > 2) return MPG123_BAD_RATE;
        pars->down_sample = static_cast<int>(value); return MPG123_OK;
    case MPG123_RVA:
        if (static_cast<unsigned long>(value) > 2) return MPG123_BAD_RVA;
        pars->rva = static_cast<int>(value); return MPG123_OK;
    case MPG123_HALFSPEED: pars->halfspeed = clamp_nonneg(value); return MPG123_OK;
    case MPG123_DOUBLESPEED: pars->doublespeed = clamp_nonneg(value); return MPG123_OK;
    case MPG123_ICY_INTERVAL: pars->icy_interval = clamp_nonneg(value); return MPG123_OK;
    case MPG123_OUTSCALE:
        pars->outscale = value != 0 ? value * (1.0 / 32768.0) : fvalue;
        return MPG123_OK;
    case MPG123_TIMEOUT:
        return value > 0 ? MPG123_NO_TIMEOUT : MPG123_OK;
    case MPG123_REMOVE_FLAGS: pars->flags &= ~value; return MPG123_OK;
    case MPG123_RESYNC_LIMIT: pars->resync_limit = value; return MPG123_OK;
    case MPG123_INDEX_SIZE: return MPG123_NO_INDEX; // 0x23 preset TERAMATI
    case MPG123_PREFRAMES:
        if (value < 0) return MPG123_BAD_VALUE;
        pars->preframes = value; return MPG123_OK;
    default: return MPG123_BAD_PARAM; // termasuk 8,9
    }
}

int mpg123_param(Mpg123Handle *mh, int type, long value, double fvalue) {
    if (!mh) return MPG123_ERR;
    int ret = mpg123_par(&mh->p, type, value, fvalue);
    if (ret != MPG123_OK) { mh->err = ret; return MPG123_ERR; }
    return MPG123_OK;
}

int mpg123_getpar(Mpg123Pars *pars, int type, long *value, double *fvalue) {
    if (!pars) return MPG123_BAD_PARS;
    long v;
    switch (type) {
    case MPG123_VERBOSE: v = pars->verbose; break;
    case MPG123_FLAGS: case MPG123_ADD_FLAGS: v = pars->flags; break;
    case MPG123_FORCE_RATE: v = pars->force_rate; break;
    case MPG123_DOWN_SAMPLE: v = pars->down_sample; break;
    case MPG123_RVA: v = pars->rva; break;
    case MPG123_HALFSPEED: v = pars->halfspeed; break;
    case MPG123_DOUBLESPEED: v = pars->doublespeed; break;
    case MPG123_ICY_INTERVAL: v = pars->icy_interval; break;
    case MPG123_OUTSCALE:
        if (fvalue) *fvalue = pars->outscale;
        if (value) *value = static_cast<long>(pars->outscale * 32768.0);
        return MPG123_OK;
    case MPG123_RESYNC_LIMIT: v = pars->resync_limit; break;
    case MPG123_INDEX_SIZE:
        if (value) *value = 0;
        return MPG123_OK;
    case MPG123_PREFRAMES:
        *value = pars->preframes; // quirk TERAMATI: tanpa cek NULL
        return MPG123_OK;
    default: return MPG123_BAD_PARAM; // 8,9,12,13 dan di luar 0..16
    }
    if (value) *value = v;
    return MPG123_OK;
}

int mpg123_getparam(Mpg123Handle *mh, int type, long *value, double *fvalue) {
    if (!mh) return MPG123_ERR;
    int ret = mpg123_getpar(&mh->p, type, value, fvalue);
    if (ret != MPG123_OK) { mh->err = ret; return MPG123_ERR; }
    return MPG123_OK;
}

int mpg123_getstate(Mpg123Handle *mh, int key, long *value, double *fvalue) {
    if (!mh) return MPG123_ERR;
    int ret;
    long v = 0;
    if (key == 1) { // INFERENSI: MPG123_ACCURATE
        v = mh->accurate;
        ret = MPG123_OK;
    } else {
        mh->err = MPG123_BAD_KEY;
        ret = MPG123_ERR;
    }
    if (value) *value = v;
    if (fvalue) *fvalue = 0;
    return ret;
}

int mpg123_eq(Mpg123Handle *mh, int channel, int band, double val) {
    if (!mh) return MPG123_ERR;
    if (band < 0 || band >= 32) { // cmp unsigned 0x20
        mh->err = MPG123_BAD_BAND;
        return MPG123_ERR;
    }
    if (channel == 3) mh->equalizer[1][band] = val; // kanan dulu, lalu kiri
    else if (channel != 1 && channel != 2) {
        mh->err = MPG123_BAD_CHANNEL;
        return MPG123_ERR;
    }
    mh->equalizer[channel == 2 ? 1 : 0][band] = val;
    mh->have_eq_settings = 1;
    return MPG123_OK;
}

double mpg123_geteq(Mpg123Handle *mh, int channel, int band) {
    if (!mh) return -1.0;
    if (band < 0 || band > 31) return 0.0;
    if (channel == 1) return mh->equalizer[0][band];
    if (channel == 2) return mh->equalizer[1][band];
    if (channel == 3) return (mh->equalizer[0][band] + mh->equalizer[1][band]) * 0.5;
    return 0.0;
}

int mpg123_open(Mpg123Handle *mh, const char *path) {
    if (!mh) return MPG123_ERR;
    frame_reset(mh);
    return INT123_open_stream(mh, path, -1);
}

int mpg123_close(Mpg123Handle *mh) {
    if (!mh) return MPG123_ERR;
    return frame_reset(mh); // quirk: bisa nilai frame_fixed_reset
}

// Pilih reader stream/icy menurut icy_interval lalu init (open_fd/handle).
static int open_with_reader(Mpg123Handle *mh) {
    if (mh->p.icy_interval >= 1) {
        mh->icy.interval = mh->p.icy_interval;
        mh->icy.next = mh->p.icy_interval;
        mh->rd = &INT123_readers[1];
    } else {
        mh->rd = &INT123_readers[0];
    }
    return mh->rd->init(mh) < 0 ? MPG123_ERR : MPG123_OK; // asr w0,#31
}

int mpg123_open_fd(Mpg123Handle *mh, int fd) {
    if (!mh) return MPG123_ERR;
    frame_reset(mh);
    free_icy(mh);
    mh->rdat.filelen = -1;
    mh->rdat.filept = fd;
    mh->rdat.flags = 0;
    return open_with_reader(mh);
}

int mpg123_open_handle(Mpg123Handle *mh, void *handle) {
    if (!mh) return MPG123_ERR;
    frame_reset(mh);
    if (!mh->rdat.r_read_handle) {
        mh->err = MPG123_BAD_CUSTOM_IO;
        return MPG123_ERR;
    }
    free_icy(mh);
    mh->rdat.filelen = -1;
    mh->rdat.filept = -1;
    mh->rdat.iohandle = handle;
    mh->rdat.flags = 0x40;
    return open_with_reader(mh);
}

int mpg123_open_feed(Mpg123Handle *mh) {
    if (!mh) return MPG123_ERR;
    frame_reset(mh);
    if (mh->p.icy_interval >= 1) {
        if (!quiet(mh)) {
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/readers.c:%i] "
                "error: Feed reader cannot do ICY parsing!\n", 1020);
        }
        return MPG123_ERR;
    }
    free_icy(mh);
    mh->rd = &INT123_readers[2];
    mh->rdat.flags = 0;
    return mh->rd->init(mh) < 0 ? MPG123_ERR : MPG123_OK;
}

int mpg123_replace_reader(Mpg123Handle *mh, void *r_read, void *r_lseek) {
    if (!mh) return MPG123_ERR;
    frame_reset(mh);
    mh->rdat.r_read = r_read;
    mh->rdat.r_lseek = r_lseek;
    return MPG123_OK;
}

int mpg123_replace_reader_handle(Mpg123Handle *mh, void *r_read, void *r_lseek, void *cleanup) {
    if (!mh) return MPG123_ERR;
    frame_reset(mh);
    mh->rdat.r_read_handle = r_read;
    mh->rdat.r_lseek_handle = r_lseek;
    mh->rdat.cleanup_handle = cleanup;
    return MPG123_OK;
}

int INT123_decode_update(Mpg123Handle *mh) {
    if (mh->num < 0) {
        if (!quiet(mh)) {
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/libmpg123.c:%i] "
                "error: decode_update() has been called before reading the first MPEG frame! "
                "Internal programming error.\n", 511);
        }
        mh->err = MPG123_BAD_DECODER_SETUP;
        return MPG123_ERR;
    }
    long freq = kFreqs[mh->sampling_frequency];
    int ret = INT123_frame_output_format(mh);
    if (ret < 0) return MPG123_ERR;
    if (ret == 1) mh->new_format = 1;
    // down_sample dari perbandingan af.rate vs freq stream (TERAMATI).
    if (mh->af.rate == freq) mh->down_sample = 0;
    else if (mh->af.rate == freq / 2) mh->down_sample = 1;
    else if (mh->af.rate == freq / 4) mh->down_sample = 2;
    else mh->down_sample = 3; // ntom
    long samples;
    if (mh->down_sample != 3) {
        mh->down_sample_sblimit = 32 >> mh->down_sample;
        samples = spf_raw(mh) >> mh->down_sample;
    } else {
        if (INT123_synth_ntom_set_step(mh) != 0) return MPG123_ERR;
        mh->down_sample_sblimit = freq > mh->af.rate
            ? static_cast<int>((mh->af.rate << 5) / freq) : 32;
        samples = ((mh->af.rate << 15) / freq * spf_raw(mh) + 32767) >> 15;
    }
    // encoding bit 0x4000 -> faktor 4, selain itu encsize (TERAMATI ldrb+bit6).
    long bytes = (mh->af.encoding & 0x4000) ? samples * 4 : samples * mh->af.encsize;
    mh->outblock = static_cast<std::size_t>(bytes * mh->af.channels);
    long mono = mh->p.flags & 7;
    // Batch48: single terbalik di rev lama. SINGLE_STEREO=-1
    // untuk output 2 channel, SINGLE_MIX=3 untuk output mono
    // (L25 konstanta + do_layer3 switch). Bukti A/B batch47
    // do_layer1: orig rc=183 (clip synth_stereo) rev rc=0 --
    // rev single=3 pada output stereo membuat do_layer1/2
    // memanggil synth_mono(fraction[3]) di luar array [2][32]
    // (simulasi host rev: single=3, rc sampah, fill separuh).
    mh->single = mono ? static_cast<int>(mono - 1) : (mh->af.channels == 1 ? 3 : -1);
    if (INT123_set_synth_functions(mh) != 0) return MPG123_ERR;
    INT123_do_rva(mh);
    return MPG123_OK;
}

std::size_t mpg123_outblock(Mpg123Handle *mh) {
    return mh ? mh->outblock : 0x24000;
}

int decode_the_frame(Mpg123Handle *mh) {
    long samples;
    if (mh->down_sample < 3) {
        samples = spf_raw(mh) >> mh->down_sample;
    } else if (mh->down_sample == 3) {
        long val = mh->ntom_val[0] + spf_raw(mh) * mh->ntom_step;
        samples = ((val < 0 ? val + 32767 : val) & ~32767L) >> 15; // batch65 csel lt TERAMATI
    } else {
        bad_down_sample(mh, 766);
        samples = 0;
    }
    long expected = ((mh->af.encoding & 0x4000) ? samples * 4
                                                : samples * mh->af.encsize)
                    * mh->af.channels;
    mh->clip += mh->do_layer(mh);
    if (static_cast<long>(mh->buffer.fill) < expected) {
        // Batch64 TERAMATI 0x2dd8c0: verbose = p.verbose
        // (+0xb578), bukan mh->verbose (+0x93e0 cpu_opts).
        if (!quiet(mh) && mh->p.verbose >= 2) {
            std::fprintf(stderr, "Note: broken frame %li, filling up with %lu zeroes, from %lu\n",
                         mh->num,
                         static_cast<unsigned long>(expected - static_cast<long>(mh->buffer.fill)),
                         static_cast<unsigned long>(mh->buffer.fill));
        }
        unsigned char fill = (mh->af.encoding & 0xf) ? *mh->conv16to8 : 0;
        std::memset(mh->buffer.data + mh->buffer.fill, fill,
                    static_cast<std::size_t>(expected - static_cast<long>(mh->buffer.fill)));
        mh->buffer.fill = static_cast<std::size_t>(expected);
        ntom_recompute(mh, mh->num + 1); // num<0 -> 16384 (loop tak jalan)
    }
    return postprocess_buffer(mh);
}

int mpg123_framebyframe_decode(Mpg123Handle *mh, long *num,
                               unsigned char **audio, std::size_t *bytes) {
    if (!audio || !bytes) return MPG123_ERR_NULL;
    if (!mh) return MPG123_BAD_HANDLE;
    if (mh->buffer.size < mh->outblock) return MPG123_NO_SPACE;
    *bytes = 0;
    mh->buffer.fill = 0;
    if (!mh->to_decode) return MPG123_OK;
    if (num) *num = mh->num;
    decode_the_frame(mh); // nilai balik diabaikan (TERAMATI)
    mh->to_ignore = 0;
    mh->to_decode = 0;
    mh->buffer.p = mh->buffer.data;
    *audio = mh->buffer.data;
    *bytes = mh->buffer.fill;
    return MPG123_OK;
}

int get_next_frame(Mpg123Handle *mh) {
    int decoder_change = mh->decoder_change;
    for (;;) {
        if (mh->to_ignore && mh->num < mh->firstframe && mh->num >= mh->ignoreframe) {
            // Frame diabaikan: tetap decode (reservoir layer3) tapi buang.
            mh->do_layer(mh);
            mh->buffer.fill = 0;
            if (mh->down_sample == 3) ntom_recompute(mh, mh->num + 1);
            mh->to_decode = 0;
            mh->to_ignore = 0;
            continue;
        }
        mh->to_decode = 0;
        int ret = INT123_read_frame(mh);
        if (ret == MPG123_NEED_MORE) return ret;
        if (ret <= 0) {
            if (ret != 0 && mh->rdat.filepos != mh->rdat.filelen) return MPG123_ERR;
            mh->track_frames = mh->num + 1;
            return MPG123_DONE;
        }
        ++mh->playnum;
        // TERAMATI disasm 0x2ddc24: cmp header_change,#1;
        // csinc decoder_change, decoder_change, wzr, le --
        // header_change>1 (frame pertama/resync) menghasilkan
        // 0+1=1, bukan 0. Nilai 0 di sini membuat
        // decode_update tak pernah jalan pada frame pertama:
        // synth/hybrid_in tetap null dan decode crash
        // (r10 lib2 mpg123_diag_rev_full/read).
        decoder_change = mh->header_change <= 1 ? decoder_change + 1 : 1;
        if (mh->num >= mh->firstframe && mh->p.doublespeed != 0 &&
            mh->playnum % mh->p.doublespeed == 0) {
            // Lewati frame ini (doublespeed), kecuali masuk rentang ignore.
            if (!(mh->to_ignore && mh->num < mh->firstframe && mh->num >= mh->ignoreframe)) {
                if (mh->lay == 3) {
                    // Geser bit reservoir 512 byte (TERAMATI memcpy).
                    mh->wordpointer = mh->bsbuf + mh->ssize - 512;
                    std::memcpy(mh->wordpointer, mh->bsbufold + mh->fsizeold - 512, 512);
                    mh->bitindex = 0;
                }
                continue;
            }
        }
        if (mh->to_ignore && mh->num < mh->firstframe && mh->num >= mh->ignoreframe)
            continue; // ditangani cabang ignore di atas putaran
        if (decoder_change) {
            if (INT123_decode_update(mh) < 0) return MPG123_ERR;
            mh->decoder_change = 0;
            mh->fresh = 0;
        }
        return MPG123_OK;
    }
}

int mpg123_framebyframe_next(Mpg123Handle *mh) {
    if (!mh) return MPG123_BAD_HANDLE;
    mh->to_decode = 0;
    mh->buffer.fill = 0;
    int ret = get_next_frame(mh);
    if (ret < 0) return ret;
    if (mh->to_decode && mh->new_format) {
        mh->new_format = 0;
        return MPG123_NEW_FORMAT;
    }
    return MPG123_OK;
}

int mpg123_decode_frame(Mpg123Handle *mh, long *num,
                        unsigned char **audio, std::size_t *bytes) {
    if (bytes) *bytes = 0;
    if (!mh) return MPG123_ERR;
    if (mh->buffer.size < mh->outblock) return MPG123_NO_SPACE;
    mh->buffer.fill = 0;
    while (!mh->to_decode) {
        int ret = get_next_frame(mh);
        if (ret < 0) return ret;
    }
    if (mh->new_format) {
        mh->new_format = 0;
        return MPG123_NEW_FORMAT;
    }
    if (num) *num = mh->num;
    decode_the_frame(mh);
    mh->to_ignore = 0;
    mh->to_decode = 0;
    mh->buffer.p = mh->buffer.data;
    if (audio) *audio = mh->buffer.data;
    if (bytes) *bytes = mh->buffer.fill;
    return MPG123_OK;
}

int mpg123_decode(Mpg123Handle *mh, const unsigned char *in, std::size_t inbytes,
                  unsigned char *out, std::size_t outbytes, std::size_t *done) {
    std::size_t written = 0;
    if (done) *done = 0;
    if (!mh) return MPG123_ERR;
    if (inbytes != 0) {
        if (!in) {
            mh->err = MPG123_NULL_BUFFER;
            return MPG123_ERR;
        }
        if (bc_add(&mh->rdat.buffer, in, inbytes) != 0) {
            if (!quiet(mh)) {
                std::fprintf(stderr,
                    "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/readers.c:%i] "
                    "error: Failed to add buffer, return: %i\n", 666, -1);
            }
            return MPG123_ERR;
        }
        if (mh->err == MPG123_ERR_READER) mh->err = MPG123_OK;
    }
    const std::size_t limit = out ? outbytes : 0;
    int ret;
    for (;;) {
        if (mh->to_decode) {
            if (mh->new_format) {
                mh->new_format = 0;
                ret = MPG123_NEW_FORMAT;
                break;
            }
            if (mh->buffer.size - mh->buffer.fill < mh->outblock) {
                ret = MPG123_NO_SPACE;
                break;
            }
            decode_the_frame(mh);
            mh->to_ignore = 0;
            mh->to_decode = 0;
            mh->buffer.p = mh->buffer.data;
        }
        if (mh->buffer.fill == 0) {
            ret = get_next_frame(mh);
            if (ret < 0) break;
            continue;
        }
        std::size_t n = mh->buffer.fill;
        if (n > limit - written) n = limit - written;
        std::memcpy(out + written, mh->buffer.p, n);
        mh->buffer.fill -= n;
        mh->buffer.p += n;
        written += n;
        if (limit <= written) { ret = MPG123_OK; break; }
    }
    if (done) *done = written;
    return ret;
}

int mpg123_read(Mpg123Handle *mh, unsigned char *out, std::size_t outbytes, std::size_t *done) {
    return mpg123_decode(mh, nullptr, 0, out, outbytes, done);
}

int mpg123_feed(Mpg123Handle *mh, const unsigned char *in, std::size_t size) {
    if (!mh) return MPG123_ERR;
    if (size == 0) return MPG123_OK;
    if (!in) {
        mh->err = MPG123_NULL_BUFFER;
        return MPG123_ERR;
    }
    if (bc_add(&mh->rdat.buffer, in, size) != 0) {
        if (!quiet(mh)) {
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/readers.c:%i] "
                "error: Failed to add buffer, return: %i\n", 666, -1);
        }
        return MPG123_ERR;
    }
    if (mh->err == MPG123_ERR_READER) mh->err = MPG123_OK;
    return MPG123_OK;
}

long mpg123_clip(Mpg123Handle *mh) {
    if (!mh) return 0; // x0 tak diubah bila NULL (TERAMATI: 0 dari argumen)
    long clip = mh->clip;
    mh->clip = 0;
    return clip;
}

int mpg123_getformat(Mpg123Handle *mh, long *rate, int *channels, int *encoding) {
    if (!mh) return MPG123_ERR;
    int ret = ensure_frame(mh);
    if (ret < 0) return ret;
    if (rate) *rate = mh->af.rate;
    if (channels) *channels = mh->af.channels;
    if (encoding) *encoding = mh->af.encoding;
    mh->new_format = 0;
    return MPG123_OK;
}

long mpg123_timeframe(Mpg123Handle *mh, double sec) {
    if (!mh) return -1;
    int ret = ensure_frame(mh);
    if (ret < 0) return ret;
    double frame_time = static_cast<double>(kTimeframeSpfTable[mh->lay]) /
                        static_cast<double>(kFreqs[mh->sampling_frequency] << mh->lsf);
    return static_cast<long>(sec / frame_time);
}

long mpg123_tell(Mpg123Handle *mh) {
    if (!mh) return -1;
    if (!mh->to_decode && mh->fresh) return 0;
    long result;
    if (mh->num < mh->firstframe || (mh->num == mh->firstframe && mh->to_decode)) {
        result = frame_samples(mh, mh->firstframe, 744);
    } else {
        long frames = mh->to_decode ? mh->num : mh->num + 1;
        result = frame_samples(mh, frames, 744)
               - static_cast<long>(mh->buffer.fill) / mh->af.encsize / mh->af.channels;
    }
    return clamp_nonneg(result);
}

long mpg123_tellframe(Mpg123Handle *mh) {
    if (!mh) return -1;
    if (mh->num < mh->firstframe) return mh->firstframe;
    if (mh->to_decode) return mh->num;
    return mh->buffer.fill == 0 ? mh->num + 1 : mh->num;
}

long mpg123_tell_stream(Mpg123Handle *mh) {
    if (!mh) return -1;
    return mh->rd->tell(mh); // tail br rd->tell (TERAMATI)
}

// Target SEEK_END dalam sampel; -1 + err bila tak diketahui.
static long seek_end_target(Mpg123Handle *mh, long off, bool may_scan) {
    if (mh->track_frames <= 0 && may_scan && (mh->rdat.flags & 4)) mpg123_scan(mh);
    if (mh->track_frames < 1) {
        mh->err = MPG123_NO_SEEK_FROM_END;
        return -1;
    }
    return frame_samples(mh, mh->track_frames, 744) - off;
}

long mpg123_seek(Mpg123Handle *mh, long sampleoff, int whence) {
    long tell = mpg123_tell(mh);
    if (whence != 0 && tell < 0) {
        if (!mh) return -1;
        mh->err = MPG123_NO_RELSEEK;
        return -1;
    }
    int ret = ensure_frame(mh);
    if (ret < 0) return ret;
    long target;
    if (whence == 0) target = sampleoff;
    else if (whence == 1) target = tell + sampleoff;
    else if (whence == 2) {
        target = seek_end_target(mh, sampleoff, true);
        if (target < 0 && mh->err == MPG123_NO_SEEK_FROM_END) return -1;
    } else {
        mh->err = MPG123_BAD_WHENCE;
        return -1;
    }
    INT123_frame_set_seek(mh, clamp_nonneg(target));
    ret = do_the_seek(mh);
    if (ret < 0) return ret;
    return mpg123_tell(mh);
}

int mpg123_scan(Mpg123Handle *mh) {
    if (!mh) return MPG123_ERR;
    if (!(mh->rdat.flags & 4)) {
        mh->err = MPG123_NO_SEEK;
        return MPG123_ERR;
    }
    if (!mh->to_decode && mh->fresh) {
        int ret = get_next_frame(mh);
        if (ret < 0) return ret == MPG123_DONE ? MPG123_OK : MPG123_ERR;
    }
    int saved_to_decode = mh->to_decode;
    int saved_to_ignore = mh->to_ignore;
    long saved_num = mh->num;
    if (mh->rd->seek_frame(mh, 0) < 0) return MPG123_ERR;
    if (mh->num != 0) return MPG123_ERR;
    mh->track_frames = 1;
    mh->track_samples = spf_raw(mh);
    while (INT123_read_frame(mh) == 1) {
        ++mh->track_frames;
        mh->track_samples += spf_raw(mh);
    }
    if (mh->rd->seek_frame(mh, saved_num) < 0) return MPG123_ERR;
    if (mh->num != saved_num) return MPG123_ERR;
    mh->to_decode = saved_to_decode;
    mh->to_ignore = saved_to_ignore;
    return MPG123_OK;
}

int do_the_seek(Mpg123Handle *mh) {
    long target = clamp_nonneg(mh->ignoreframe);
    mh->buffer.fill = 0;
    if (mh->num < mh->firstframe) {
        mh->to_decode = 0;
        if (mh->num > target) return MPG123_OK;
    }
    if (mh->num == target) {
        if (mh->to_decode) return MPG123_OK;
        if (target < mh->firstframe) return MPG123_OK;
    }
    if (mh->num == target - 1) {
        mh->to_decode = 0;
        return MPG123_OK;
    }
    // Reset keadaan decoder (tanpa tutup reader/format/xing).
    mh->buffer.fill = 0;
    mh->bsnum = 0;
    mh->bsbuf = mh->bsspace + 0xf80;
    mh->bsbufold = mh->bsspace + 0xf80;
    mh->bitreservoir = 0;
    if (mh->rawbuffs) std::memset(mh->rawbuffs, 0, static_cast<std::size_t>(mh->rawbuffss));
    std::memset(mh->bsspace, 0, 0x1f00);
    std::memset(mh->ssave, 0, sizeof(mh->ssave));
    std::memset(mh->hybrid_block, 0, 0x4808);
    if (mh->down_sample == 3) ntom_recompute(mh, target);
    int ret = mh->rd->seek_frame(mh, target);
    if (ret < 0) return ret;
    if (mh->num < mh->firstframe) mh->to_decode = 0;
    mh->playnum = mh->num;
    return MPG123_OK;
}

long mpg123_feedseek(Mpg123Handle *mh, long sampleoff, int whence, long *input_offset) {
    long tell = mpg123_tell(mh);
    if (tell < 0) return tell;
    if (!input_offset) {
        mh->err = MPG123_NULL_POINTER;
        return -1;
    }
    int ret = ensure_frame(mh);
    if (ret < 0) return ret;
    long target;
    if (whence == 0) target = sampleoff;
    else if (whence == 1) target = tell + sampleoff;
    else if (whence == 2) {
        target = seek_end_target(mh, sampleoff, false);
        if (target < 0 && mh->err == MPG123_NO_SEEK_FROM_END) return -1;
    } else {
        mh->err = MPG123_BAD_WHENCE;
        return -1;
    }
    INT123_frame_set_seek(mh, clamp_nonneg(target));
    mh->buffer.fill = 0;
    *input_offset = mh->rdat.buffer.size + mh->rdat.buffer.streampos;
    long target_frame = clamp_nonneg(mh->ignoreframe);
    if (mh->num < mh->firstframe) mh->to_decode = 0;
    if ((mh->num == target_frame && mh->to_decode) || mh->num == target_frame - 1)
        return mpg123_tell(mh);
    long est_frame = 0;
    long est_offset = 0;
    if (!(mh->p.flags & MPG123_FUZZY)) {
        mh->oldhead = 0;
        mh->firsthead = 0;
    } else {
        est_frame = target_frame;
        est_offset = mh->audio_start;
        if (mh->xing_toc && mh->track_frames >= 1 && mh->rdat.filelen >= 1) {
            mh->accurate = 0;
            mh->silent_resync = 1; // strh 0x100 di 0x9490 (TERAMATI)
            long idx = static_cast<long>(est_frame * 100.0 / mh->track_frames);
            if (idx < 0) idx = 0;
            if (idx > 99) idx = 99;
            est_frame = static_cast<long>(idx / 100.0 * mh->track_frames);
            est_offset = static_cast<long>(mh->xing_toc[idx] / 256.0 * mh->rdat.filelen);
        } else if (mh->mean_framesize > 0) {
            mh->accurate = 0;
            mh->silent_resync = 1;
            est_offset = static_cast<long>(mh->audio_start + mh->mean_framesize * est_frame);
        } else {
            est_frame = 0;
        }
    }
    long diff = est_offset - mh->rdat.buffer.streampos;
    if (diff >= 0 && diff < mh->rdat.buffer.size) {
        mh->rdat.buffer.pos = diff;
        est_offset = mh->rdat.buffer.streampos + mh->rdat.buffer.size;
    } else {
        // Bebaskan rantai node buffer: {data@0, ..., next@24} (TERAMATI).
        struct Node { void *data; long a; long b; Node *next; };
        Node *node = static_cast<Node *>(mh->rdat.buffer.head);
        while (node) {
            Node *next = node->next;
            std::free(node->data);
            std::free(node);
            node = next;
        }
        mh->rdat.buffer.head = nullptr;
        mh->rdat.buffer.tail = nullptr;
        mh->rdat.buffer.size = 0;
        mh->rdat.buffer.pos = 0;
        mh->rdat.buffer.fill = 0;
        mh->rdat.buffer.streampos = est_offset;
    }
    mh->num = est_frame - 1;
    *input_offset = est_offset;
    if (*input_offset < 0) return -1;
    return mpg123_tell(mh);
}

long mpg123_seek_frame(Mpg123Handle *mh, long frameoff, int whence) {
    if (!mh) return -1;
    int ret = ensure_frame(mh);
    if (ret < 0) return ret;
    long target;
    if (whence == 0) target = frameoff;
    else if (whence == 1) target = mh->num + frameoff;
    else if (whence == 2) {
        if (mh->track_frames < 1) {
            mh->err = MPG123_NO_SEEK_FROM_END;
            return -1;
        }
        target = mh->track_frames - frameoff;
    } else {
        mh->err = MPG123_BAD_WHENCE;
        return -1;
    }
    if (target < 0) target = 0;
    else if (mh->track_frames >= 1 && target >= mh->track_frames)
        target = mh->track_frames;
    mh->firstframe = target;
    long pre = mh->p.preframes;
    if (mh->lay == 3 && pre >= 1) ++pre;
    if (pre > 2 && mh->lay != 3) pre = 2;
    mh->ignoreframe = target - pre;
    ret = do_the_seek(mh);
    if (ret < 0) return ret;
    return mpg123_tellframe(mh);
}

int mpg123_set_filesize(Mpg123Handle *mh, long size) {
    if (!mh) return MPG123_ERR;
    mh->rdat.filelen = size;
    return MPG123_OK;
}

long mpg123_length(Mpg123Handle *mh) {
    if (!mh) return -1;
    int ret = ensure_frame(mh);
    if (ret < 0) return ret;
    long samples;
    if (mh->track_samples >= 0) {
        samples = mh->track_samples;
    } else if (mh->track_frames >= 1) {
        samples = mh->track_frames * spf_raw(mh);
    } else if (mh->rdat.filelen < 1) {
        if (mh->rdat.filelen == 0) return mpg123_tell(mh);
        return -1;
    } else {
        double mean = mh->mean_framesize;
        if (mean == 0) {
            int lay = mh->lay;
            if (lay >= 1 && lay <= 3) {
                // koefisien {48000,144000,144000} di 0x71CDE0 (TERAMATI)
                static const double kCoeff[3] = {48000.0, 144000.0, 144000.0};
                int bitrate = kTabsel[mh->lsf][lay - 1][mh->bitrate_index];
                mean = kCoeff[lay - 1] * bitrate /
                       static_cast<double>(kFreqs[mh->sampling_frequency] << mh->lsf);
            } else {
                mean = 1.0;
            }
        }
        double spf = spf_raw(mh); // 384/1152/576 (TERAMATI konstanta double)
        samples = static_cast<long>(mh->rdat.filelen / mean * spf);
    }
    if (mh->down_sample < 3) return samples >> mh->down_sample;
    if (mh->down_sample != 3) {
        bad_down_sample(mh, 724);
        return 0;
    }
    // ntom per potongan spf (TERAMATI: chunk = min(sisa, spf)).
    if (samples < 1) return 0;
    long val = 16384, total = 0, remaining = samples;
    const long spf = spf_raw(mh);
    while (remaining > 0) {
        long chunk = remaining > spf ? spf : remaining;
        val += chunk * mh->ntom_step;
        long rounded = (val < 0 ? val + 32767 : val) & ~32767L; // batch65 csel lt TERAMATI 0x2dd970
        total += rounded >> 15;
        val -= rounded;
        remaining -= chunk;
    }
    return total;
}

int mpg123_meta_check(Mpg123Handle *mh) {
    return mh ? mh->metaflags : 0; // NULL: x0 tetap 0 (TERAMATI)
}

int mpg123_id3(Mpg123Handle *mh, unsigned char **v1, Mpg123Id3v2 **v2) {
    if (v1) *v1 = nullptr;
    if (v2) *v2 = nullptr;
    if (!mh) return MPG123_ERR;
    if ((mh->metaflags & 3) == 0) return MPG123_OK;
    INT123_id3_link(mh);
    if (v1 && (mh->rdat.flags & 2)) *v1 = mh->id3buf;
    if (v2) *v2 = &mh->id3v2;
    mh->metaflags = (mh->metaflags & ~3) | 2;
    return MPG123_OK;
}

int mpg123_icy(Mpg123Handle *mh, char **icy_meta) {
    if (!mh) return MPG123_ERR;
    if (!icy_meta) {
        mh->err = MPG123_NULL_POINTER;
        return MPG123_ERR;
    }
    *icy_meta = nullptr;
    if (mh->metaflags & 0xc) {
        *icy_meta = mh->icy.data;
        mh->metaflags = (mh->metaflags & ~0xc) | 8;
    }
    return MPG123_OK;
}

char *mpg123_icy2utf8(const char *icy_text) {
    return INT123_icy2utf8(icy_text, 0);
}

int mpg123_enc_from_id3(unsigned char id3_enc) {
    return id3_enc <= 3 ? kEncFromId3Table[id3_enc] : 0;
}

namespace {
// mpg123_resize_string ter-inline: pastikan kapasitas persis `need`.
// need==0 membebaskan. Gagal: bebaskan + nolkan, return false.
bool resize_string(Mpg123String *sb, std::size_t need) {
    if (need == 0) {
        if (sb->size && sb->p) std::free(sb->p);
        sb->p = nullptr;
        sb->size = 0;
        sb->fill = 0;
        return true;
    }
    if (sb->size != need) {
        char *p = sb->p ? static_cast<char *>(std::realloc(sb->p, need))
                        : static_cast<char *>(std::malloc(need));
        if (!p) {
            if (sb->p) std::free(sb->p);
            sb->p = nullptr;
            sb->size = 0;
            sb->fill = 0;
            return false;
        }
        sb->p = p;
        sb->size = need;
    }
    return true;
}

void free_string(Mpg123String *sb) {
    if (sb->p) std::free(sb->p);
    sb->p = nullptr;
    sb->size = 0;
    sb->fill = 0;
}

// Lewati byte nol di depan (pola berulang store_utf8): berhenti saat
// size <= limit atau byte bukan nol.
void skip_leading_zeros(const unsigned char *&src, std::size_t &size, std::size_t limit) {
    while (size > limit && src[0] == 0) {
        ++src;
        --size;
    }
}
} // namespace

int mpg123_store_utf8(Mpg123String *sb, int encoding,
                      const unsigned char *source, std::size_t size) {
    // encoding (INFERENSI nama): 1=utf8, 2=latin1, 3/4=icy, 5/6=utf16bom, 7=utf16be
    switch (encoding) {
    case 1: { // salin apa adanya
        skip_leading_zeros(source, size, 1);
        if (!resize_string(sb, size + 1)) break;
        if (size) std::memcpy(sb->p, source, size);
        sb->p[size] = '\0';
        sb->fill = size + 1;
        break;
    }
    case 2: { // latin1 -> utf8
        skip_leading_zeros(source, size, 1);
        if (size == 0) size = 1; // TERAMATI: baca 1 byte walau kosong
        std::size_t out_len = size;
        for (std::size_t i = 0; i < size; ++i)
            if (source[i] >= 0x80) ++out_len;
        if (!resize_string(sb, out_len + 1)) break;
        char *dst = sb->p;
        for (std::size_t i = 0; i < size; ++i) {
            unsigned char c = source[i];
            if (c < 0x80) {
                *dst++ = static_cast<char>(c);
            } else {
                *dst++ = static_cast<char>(0xc0 | (c >> 6));
                *dst++ = static_cast<char>(0x80 | (c & 0x3f));
            }
        }
        sb->p[out_len] = '\0';
        sb->fill = out_len + 1;
        break;
    }
    case 3:
    case 4: { // icy: sumber harus NUL-terminated
        free_string(sb);
        if (source[size - 1] != 0) break;
        char *conv = INT123_icy2utf8(reinterpret_cast<const char *>(source),
                                     encoding == 4 ? 1 : 0);
        if (!conv) break;
        sb->fill = 0;
        mpg123_add_substring(sb, conv, 0, std::strlen(conv));
        std::free(conv);
        break;
    }
    case 5:
    case 6:
        skip_leading_zeros(source, size, 2);
        convert_utf16bom(sb, source, size & ~std::size_t(1), 0);
        break;
    case 7:
        convert_utf16bom(sb, source, size & ~std::size_t(1), 0);
        break;
    default:
        free_string(sb);
        break;
    }
    return sb->fill != 0 ? 1 : 0;
}

int mpg123_index(Mpg123Handle *mh, long **offsets, long *step, std::size_t *fill) {
    if (!mh) return MPG123_ERR;
    if (!offsets || !step || !fill) {
        mh->err = MPG123_BAD_INDEX_PAR;
        return MPG123_ERR;
    }
    *offsets = nullptr;
    *step = 0;
    *fill = 0;
    return MPG123_OK;
}

int mpg123_set_index(Mpg123Handle *mh, long *, long, std::size_t) {
    if (mh) mh->err = MPG123_MISSING_FEATURE; // index mati di build ini
    return MPG123_ERR;
}

void mpg123_delete(Mpg123Handle *mh) {
    if (!mh) return;
    frame_reset(mh);
    INT123_frame_exit(mh); // shortcut: pembebasan buffer milik frame_exit eksternal, upgrade saat chunk frame masuk
    std::free(mh);
}

const char *mpg123_plain_strerror(int errcode) {
    // Tabel 43 string di 0x8223B0 -> rodata 0x71F073.. (TERAMATI isi persis).
    static const char *const kErrors[43] = {
        "No error... (code 0)",
        "Unable to set up output format! (code 1)",
        "Invalid channel number specified. (code 2)",
        "Invalid sample rate specified. (code 3)",
        "Unable to allocate memory for 16 to 8 converter table! (code 4)",
        "Bad parameter id! (code 5)",
        "Bad buffer given -- invalid pointer or too small size. (code 6)",
        "Out of memory -- some malloc() failed. (code 7)",
        "You didn't initialize the library! (code 8)",
        "Invalid decoder choice. (code 9)",
        "Invalid mpg123 handle. (code 10)",
        "Unable to initialize frame buffers (out of memory?)! (code 11)",
        "Invalid RVA mode. (code 12)",
        "This build doesn't support gapless decoding. (code 13)",
        "Not enough buffer space. (code 14)",
        "Incompatible numeric data types. (code 15)",
        "Bad equalizer band. (code 16)",
        "Null pointer given where valid storage address needed. (code 17)",
        "Error reading the stream. (code 18)",
        "Cannot seek from end (end is not known). (code 19)",
        "Invalid 'whence' for seek function. (code 20)",
        "Build does not support stream timeouts. (code 21)",
        "File access error. (code 22)",
        "Seek not supported by stream. (code 23)",
        "No stream opened. (code 24)",
        "Bad parameter handle. (code 25)",
        "Invalid parameter addresses for index retrieval. (code 26)",
        "Lost track in the bytestream and did not attempt resync. (code 27)",
        "Failed to find valid MPEG data within limit on resync. (code 28)",
        "No 8bit encoding possible. (code 29)",
        "Stack alignment is not good. (code 30)",
        "You gave me a NULL buffer? (code 31)",
        "File position is screwed up, please do an absolute seek (code 32)",
        "Inappropriate NULL-pointer provided.",
        "Bad key value given.",
        "There is no frame index (disabled in this build).",
        "Frame index operation failed.",
        "Decoder setup failed (invalid combination of settings?)",
        "Feature not in this build.",
        "Some bad value has been provided.",
        "Low-level seeking has failed (call to lseek(), usually).",
        "Custom I/O obviously not prepared.",
        "Overflow in LFS (large file support) conversion.",
    };
    if (errcode >= 0 && errcode <= 42) return kErrors[errcode];
    switch (errcode) {
    case MPG123_DONE: return "Message: I am done with this track.";
    case MPG123_NEW_FORMAT: return "Message: Prepare for a changed audio format (query the new one)!";
    case MPG123_NEED_MORE: return "Message: Feed me more input data!";
    case MPG123_ERR: return "A generic mpg123 error.";
    default: return "I have no idea - an unknown error code!";
    }
}

int mpg123_errcode(Mpg123Handle *mh) {
    return mh ? mh->err : MPG123_BAD_HANDLE;
}

const char *mpg123_strerror(Mpg123Handle *mh) {
    return mpg123_plain_strerror(mh ? mh->err : MPG123_BAD_HANDLE);
}

} // namespace l21mpg123

// Alias nama polos asli (audit undefined-only arsip rev): impl
// reversed ada di namespace chunk ini, tetapi referensi TU lain
// + adapter mengacu nama polos dynsym asli; tanpa alias simbol
// itu undefined di arsip rev dan mengikat libGTASA.so asli,
// rev_<nama> adapter tidak ada. Badan = impl namespace persis
// (alias, bukan salinan).
extern "C" void mpg123_delete(l21mpg123::Mpg123Handle*) __attribute__((alias("_ZN9l21mpg12313mpg123_deleteEPNS_12Mpg123HandleE")));
extern "C" void mpg123_exit() __attribute__((alias("_ZN9l21mpg12311mpg123_exitEv")));
extern "C" int mpg123_feed(l21mpg123::Mpg123Handle*, const unsigned char*, std::size_t) __attribute__((alias("_ZN9l21mpg12311mpg123_feedEPNS_12Mpg123HandleEPKhm")));
extern "C" long mpg123_feedseek(l21mpg123::Mpg123Handle*, long, int, long*) __attribute__((alias("_ZN9l21mpg12315mpg123_feedseekEPNS_12Mpg123HandleEliPl")));
extern "C" int mpg123_getformat(l21mpg123::Mpg123Handle*, long*, int*, int*) __attribute__((alias("_ZN9l21mpg12316mpg123_getformatEPNS_12Mpg123HandleEPlPiS3_")));
extern "C" long mpg123_length(l21mpg123::Mpg123Handle*) __attribute__((alias("_ZN9l21mpg12313mpg123_lengthEPNS_12Mpg123HandleE")));
extern "C" const char* mpg123_plain_strerror(int) __attribute__((alias("_ZN9l21mpg12321mpg123_plain_strerrorEi")));
extern "C" int mpg123_init() __attribute__((alias("_ZN9l21mpg12311mpg123_initEv")));
extern "C" l21mpg123::Mpg123Handle* mpg123_new(const char*, int*) __attribute__((alias("_ZN9l21mpg12310mpg123_newEPKcPi")));
extern "C" int mpg123_open_feed(l21mpg123::Mpg123Handle*) __attribute__((alias("_ZN9l21mpg12316mpg123_open_feedEPNS_12Mpg123HandleE")));
extern "C" std::size_t mpg123_outblock(l21mpg123::Mpg123Handle*) __attribute__((alias("_ZN9l21mpg12315mpg123_outblockEPNS_12Mpg123HandleE")));
extern "C" int mpg123_param(l21mpg123::Mpg123Handle*, int, long, double) __attribute__((alias("_ZN9l21mpg12312mpg123_paramEPNS_12Mpg123HandleEild")));
extern "C" int mpg123_read(l21mpg123::Mpg123Handle*, unsigned char*, std::size_t, std::size_t*) __attribute__((alias("_ZN9l21mpg12311mpg123_readEPNS_12Mpg123HandleEPhmPm")));
extern "C" int mpg123_set_filesize(l21mpg123::Mpg123Handle*, long) __attribute__((alias("_ZN9l21mpg12319mpg123_set_filesizeEPNS_12Mpg123HandleEl")));
