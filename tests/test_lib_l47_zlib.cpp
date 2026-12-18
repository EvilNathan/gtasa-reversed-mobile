// Tes L47_zlib. Link: -lz (wrapper platform). Stub hanya di tes ini.
#include "../source/library/zlib/L47Zlib.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace z = gtasa::lib::zlib113;

static std::string raw_inflate(const unsigned char* data, std::size_t len) {
    z_stream zs{};
    assert(z::inflateInit2_(&zs, -15, ZLIB_VERSION, sizeof(zs)) == Z_OK);
    std::string out(65536, '\0');
    zs.next_in = const_cast<unsigned char*>(data);
    zs.avail_in = static_cast<unsigned>(len);
    zs.next_out = reinterpret_cast<unsigned char*>(out.data());
    zs.avail_out = static_cast<unsigned>(out.size());
    int ret = z::inflate(&zs, Z_FINISH);
    assert(ret == Z_STREAM_END);
    out.resize(zs.total_out);
    assert(z::inflateEnd(&zs) == Z_OK);
    return out;
}

int main() {
    // Round-trip deflate/inflate + dictionary/params/copy/reset/syncpoint
    std::string msg = "hello zlib 1.1.3 hello zlib hello hello";
    z_stream ds{};
    assert(z::deflateInit_(&ds, 6, ZLIB_VERSION, sizeof(ds)) == Z_OK);
    assert(z::deflateParams(&ds, 9, Z_DEFAULT_STRATEGY) == Z_OK);
    std::vector<unsigned char> comp(4096);
    ds.next_in = reinterpret_cast<unsigned char*>(msg.data());
    ds.avail_in = static_cast<unsigned>(msg.size());
    ds.next_out = comp.data();
    ds.avail_out = static_cast<unsigned>(comp.size());
    assert(z::deflate(&ds, Z_FINISH) == Z_STREAM_END);
    std::size_t comp_len = ds.total_out;
    z_stream copy{};
    assert(z::deflateCopy(&copy, &ds) == Z_OK);
    assert(z::deflateEnd(&copy) == Z_OK);
    assert(z::deflateReset(&ds) == Z_OK);
    assert(z::deflateEnd(&ds) == Z_OK);

    z_stream is{};
    assert(z::inflateInit_(&is, ZLIB_VERSION, sizeof(is)) == Z_OK);
    std::string out(4096, '\0');
    is.next_in = comp.data();
    is.avail_in = static_cast<unsigned>(comp_len);
    is.next_out = reinterpret_cast<unsigned char*>(out.data());
    is.avail_out = static_cast<unsigned>(out.size());
    assert(z::inflate(&is, Z_FINISH) == Z_STREAM_END);
    assert(out.compare(0, msg.size(), msg) == 0);
    assert(z::inflateSyncPoint(&is) >= 0);
    assert(z::inflateSyncPoint(nullptr) == Z_STREAM_ERROR);
    assert(z::inflateReset(&is) == Z_OK);
    assert(z::inflateEnd(&is) == Z_OK);

    // Dictionary round-trip
    const unsigned char dict[] = "hello zlib ";
    z_stream d2{}, i2{};
    assert(z::deflateInit2_(&d2, 6, Z_DEFLATED, 15, 8, 0, ZLIB_VERSION, sizeof(d2)) == Z_OK);
    assert(z::deflateSetDictionary(&d2, dict, sizeof(dict) - 1) == Z_OK);
    unsigned long dict_id = d2.adler;
    d2.next_in = reinterpret_cast<unsigned char*>(msg.data());
    d2.avail_in = static_cast<unsigned>(msg.size());
    d2.next_out = comp.data();
    d2.avail_out = static_cast<unsigned>(comp.size());
    assert(z::deflate(&d2, Z_FINISH) == Z_STREAM_END);
    comp_len = d2.total_out;
    assert(z::deflateEnd(&d2) == Z_OK);
    assert(z::inflateInit2_(&i2, 15, ZLIB_VERSION, sizeof(i2)) == Z_OK);
    i2.next_in = comp.data();
    i2.avail_in = static_cast<unsigned>(comp_len);
    i2.next_out = reinterpret_cast<unsigned char*>(out.data());
    i2.avail_out = static_cast<unsigned>(out.size());
    assert(z::inflate(&i2, Z_NO_FLUSH) == Z_NEED_DICT);
    assert(i2.adler == dict_id);
    assert(z::inflateSetDictionary(&i2, dict, sizeof(dict) - 1) == Z_OK);
    assert(z::inflate(&i2, Z_FINISH) == Z_STREAM_END);
    assert(out.compare(0, msg.size(), msg) == 0);
    { int sr = z::inflateSync(&i2); assert(sr == Z_OK || sr == Z_BUF_ERROR); }  // sesudah stream-end: platform
    assert(z::inflateEnd(&i2) == Z_OK);

    // gz file: write/printf/putc/puts/flush/close, read/getc/gets/seek/tell/eof/error
    const char* path = "/tmp/l47_zlib_test.gz";
    gzFile wf = z::gzopen(path, "wb");
    assert(wf);
    assert(z::gzsetparams(wf, 6, Z_DEFAULT_STRATEGY) == Z_OK);
    assert(z::gzwrite(wf, "line1\n", 6) == 6);
    assert(z::gzprintf(wf, "num=%d\n", 42) == 7);
    assert(z::gzputc(wf, 'X') == 'X');
    assert(z::gzputs(wf, "tail") == 4);
    assert(z::gzflush(wf, Z_SYNC_FLUSH) == Z_OK);
    assert(z::gzclose(wf) == Z_OK);

    gzFile rf = z::gz_open(path, "rb", -1);
    assert(rf);
    char buf[64] = {};
    assert(z::gzgets(rf, buf, sizeof(buf)) && std::strcmp(buf, "line1\n") == 0);
    assert(z::gztell(rf) == 6);
    assert(z::gzgetc(rf) == 'n');
    assert(z::gzseek(rf, 0, SEEK_SET) == 0);
    assert(z::gzread(rf, buf, 6) == 6 && std::memcmp(buf, "line1\n", 6) == 0);
    assert(z::gzrewind(rf) == 0);
    int err = 0;
    assert(z::gzerror(rf, &err) != nullptr);
    while (z::gzread(rf, buf, sizeof(buf)) > 0) {}
    assert(z::gzeof(rf) == 1);
    assert(z::gzeof(nullptr) == 0);
    assert(z::gzclose(rf) == Z_OK);

    // z::gzdopen
    std::FILE* f = std::fopen(path, "rb");
    assert(f);
    gzFile df = z::gzdopen(fileno(f), "rb");
    assert(df && z::gzgetc(df) == 'l');
    assert(z::gzclose(df) == Z_OK);  // ikut menutup fd

    // check_header: gzip asli + transparan
    std::FILE* hf = std::fopen(path, "rb");
    z::GzStream gs;
    gs.file = hf;
    gs.inbuf = static_cast<unsigned char*>(std::malloc(0x4000));
    assert(z::check_header(&gs) == 0 && gs.transparent == 0);
    std::free(gs.inbuf);
    std::fclose(hf);
    hf = std::tmpfile();
    std::fputs("plain", hf);
    std::rewind(hf);
    z::GzStream gs2;
    gs2.file = hf;
    gs2.inbuf = static_cast<unsigned char*>(std::malloc(0x4000));
    assert(z::check_header(&gs2) == 0 && gs2.transparent == 1);
    assert(gs2.stream.avail_in == 5 && gs2.stream.next_in[0] == 'p');
    std::free(gs2.inbuf);
    std::fclose(hf);

    // Internal: trees tally/build/send/compress/flush/align/stored
    std::vector<unsigned char> pending(65536), lbuf(4096);
    std::vector<std::uint16_t> distbuf(4096);
    z::DeflateState s;
    s.pending = pending.data();
    s.pending_capacity = pending.size();
    s.l_buf = lbuf.data();
    s.dist_buf = distbuf.data();
    s.lit_bufsize = 4096;
    z::_tr_init(&s);
    std::string text = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa bbbb aaaa";
    for (char c : text) z::_tr_tally(&s, 0, static_cast<unsigned char>(c));
    z::_tr_tally(&s, 5, 10 - 3);  // match panjang 10 jarak 5
    assert(s.dyn_ltree['a'].freq > 30);
    assert(s.matches == 1);
    z::build_tree(&s, &s.l_desc);
    z::build_tree(&s, &s.d_desc);
    assert(s.l_desc.max_code >= 256);
    assert(s.dyn_ltree['a'].len > 0 && s.dyn_ltree['a'].len <= 15);
    // pqdownheap: heap property sesudah build (root terkecil di antara sisa)
    z::send_tree(&s, s.dyn_ltree, s.l_desc.max_code);  // hitung freq bl
    assert(s.bl_tree[18].freq > 0 || s.bl_tree[17].freq > 0);
    z::build_tree(&s, &s.bl_desc);
    std::size_t before = s.pending_count;
    z::send_tree(&s, s.dyn_ltree, s.l_desc.max_code);  // kirim bit
    assert(s.pending_count > before || s.bi_valid > 0);

    // z::_tr_flush_block static/stored menghasilkan raw z::deflate valid
    s.pending_count = 0; s.bi_buf = 0; s.bi_valid = 0;
    z::_tr_init(&s);
    for (int i = 0; i < 200; ++i) z::_tr_tally(&s, 0, 'a');
    std::string a200(200, 'a');
    z::_tr_flush_block(&s, a200.data(), a200.size(), 1);
    assert(raw_inflate(pending.data(), s.pending_count) == std::string(200, 'a'));

    s.pending_count = 0; s.bi_buf = 0; s.bi_valid = 0;
    z::_tr_init(&s);
    z::_tr_stored_block(&s, "stored!", 7, 1);
    assert(raw_inflate(pending.data(), s.pending_count) == "stored!");

    s.pending_count = 0; s.bi_buf = 0; s.bi_valid = 0;
    z::_tr_init(&s);
    z::_tr_align(&s);
    assert(s.pending_count > 0);

    // fill_window + z::longest_match
    std::vector<unsigned char> window(65536, 0);
    std::vector<z::Pos> prev(32768, 0), head(32768, 0);
    z::DeflateState w;
    w.window = window.data();
    w.prev = prev.data();
    w.head = head.data();
    std::string data = "ZabcabcabcabcXYZabcabc";  // posisi 0 = sentinel rantai prev
    w.next_in = reinterpret_cast<const unsigned char*>(data.data());
    w.avail_in = static_cast<unsigned>(data.size());
    z::fill_window(&w);
    assert(w.lookahead == data.size());
    w.strstart = 4;
    w.lookahead = static_cast<unsigned>(data.size()) - 3;
    unsigned len = z::longest_match(&w, 1);
    assert(len >= 9 && w.match_start == 1);

    // deflate_stored/fast/slow -> raw z::deflate valid
    for (int mode = 0; mode < 3; ++mode) {
        z::DeflateState d;
        d.window = window.data();
        std::memcpy(window.data(), data.data(), data.size());
        d.strstart = 0;
        d.lookahead = static_cast<unsigned>(data.size());
        d.pending = pending.data();
        d.pending_capacity = pending.size();
        d.level = 6;
        z::BlockState bs = mode == 0 ? z::deflate_stored(&d, Z_FINISH)
                        : mode == 1 ? z::deflate_fast(&d, Z_FINISH)
                                    : z::deflate_slow(&d, Z_FINISH);
        assert(bs == z::BlockState::finish_done);
        assert(raw_inflate(pending.data(), d.pending_count) == data);
    }

    std::printf("test_lib_l47_zlib OK\n");
    return 0;
}
