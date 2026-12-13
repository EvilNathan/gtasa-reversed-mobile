#include "Sha256.h"

#include <cstdio>
#include <cstring>

// Compact SHA-256 (FIPS 180-4), written for this repo. Verified against
// sha256sum of the locked target in the host tests' companion check
// (tools/selftest prints the digest it computes on device).
namespace gtarev {
namespace {

struct Sha256 {
    std::uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                          0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::uint64_t len = 0;
    std::uint8_t buf[64];
    std::size_t buflen = 0;

    static std::uint32_t Ror(std::uint32_t x, int n) {
        return (x >> n) | (x << (32 - n));
    }

    void Block(const std::uint8_t* p) {
        static const std::uint32_t k[64] = {
            0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
            0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
            0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
            0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
            0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
            0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
            0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
            0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
        std::uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (p[i*4] << 24) | (p[i*4+1] << 16) | (p[i*4+2] << 8) | p[i*4+3];
        }
        for (int i = 16; i < 64; ++i) {
            std::uint32_t s0 = Ror(w[i-15],7) ^ Ror(w[i-15],18) ^ (w[i-15] >> 3);
            std::uint32_t s1 = Ror(w[i-2],17) ^ Ror(w[i-2],19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        std::uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; ++i) {
            std::uint32_t S1 = Ror(e,6) ^ Ror(e,11) ^ Ror(e,25);
            std::uint32_t ch = (e & f) ^ (~e & g);
            std::uint32_t t1 = hh + S1 + ch + k[i] + w[i];
            std::uint32_t S0 = Ror(a,2) ^ Ror(a,13) ^ Ror(a,22);
            std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            std::uint32_t t2 = S0 + maj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
    }

    void Update(const std::uint8_t* data, std::size_t size) {
        len += size;
        while (size) {
            std::size_t take = 64 - buflen;
            if (take > size) take = size;
            std::memcpy(buf + buflen, data, take);
            buflen += take; data += take; size -= take;
            if (buflen == 64) { Block(buf); buflen = 0; }
        }
    }

    void Final(std::uint8_t out[32]) {
        std::uint64_t bits = len * 8;
        std::uint8_t pad = 0x80;
        Update(&pad, 1);
        std::uint8_t zero = 0;
        while (buflen != 56) Update(&zero, 1);
        std::uint8_t lenbuf[8];
        for (int i = 0; i < 8; ++i) lenbuf[i] = bits >> (56 - i * 8);
        // Feed length without counting it: buflen hits 64 and flushes.
        std::memcpy(buf + 56, lenbuf, 8);
        Block(buf);
        for (int i = 0; i < 8; ++i) {
            out[i*4] = h[i] >> 24; out[i*4+1] = h[i] >> 16;
            out[i*4+2] = h[i] >> 8; out[i*4+3] = h[i];
        }
    }
};

} // namespace

std::string Sha256FileHex(const char* path) {
    std::FILE* file = std::fopen(path, "rb");
    if (!file) return "";
    Sha256 ctx;
    std::uint8_t chunk[65536];
    std::size_t read;
    while ((read = std::fread(chunk, 1, sizeof(chunk), file)) > 0) {
        ctx.Update(chunk, read);
    }
    const bool ok = std::feof(file) != 0;
    std::fclose(file);
    if (!ok) return "";
    std::uint8_t digest[32];
    ctx.Final(digest);
    char hex[65];
    for (int i = 0; i < 32; ++i) std::snprintf(hex + i * 2, 3, "%02x", digest[i]);
    return std::string(hex, 64);
}

} // namespace gtarev
