// L27NvMatrix.cpp — chunk L27_nv_libs, lihat header untuk konvensi.
// Semua rumus/urutan operasi TERAMATI dari disassembly libGTASA.so
// (ab39a4ce...); penyimpangan tidak ada yang disengaja.
#include "L27NvMatrix.h"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace {

// Faktor derajat->radian persis konstanta .rodata 0x713dc0 (bits 0x3c8efa35).
constexpr float kDegToRad = 0.01745329238474369f;
// Epsilon cek panjang sumbu, .rodata 0x7338d0 (bits 0x34000000 = FLT_EPSILON).
constexpr float kAxisEpsilon = 1.1920928955078125e-07f;

void ZeroMat(float (*m)[4]) {
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r) m[c][r] = 0.0f;
}

// Quaternion rotasi sumbu-sudut persis BuildRotRad/MultRotRad:
// len2 = ((y*y + x*x) + z*z) fused; bila sqrt(len2) <= epsilon, q=(0,0,0,1)
// (sin/cos tidak dipanggil). Selain itu half=angle*0.5, sinf dipanggil
// sebelum cosf (TERAMATI urutan PLT), q_xyz = axis * (sin(half)/len).
struct Quat { float x, y, z, w; };
Quat AxisAngleQuat(const float* axis, float angle) {
    const float ax = axis[0], ay = axis[1], az = axis[2];
    float len2 = ay * ay;
    len2 = std::fma(ax, ax, len2);
    len2 = std::fma(az, az, len2);
    const float len = std::sqrt(len2);
    Quat q{0.0f, 0.0f, 0.0f, 1.0f};
    if (len <= kAxisEpsilon) return q;  // NaN: perbandingan false, lanjut
    const float half = angle * 0.5f;
    const float s = std::sin(half);
    const float scale = s / len;
    q.x = ax * scale;
    q.y = ay * scale;
    q.z = az * scale;
    q.w = std::cos(half);
    return q;
}

// Elemen matriks rotasi quaternion dengan urutan operasi BuildRotRad.
// Mengisi r[kolom][baris] untuk 3x3 kiri-atas.
void QuatRotMat3(const Quat& q, float (*r)[4]) {
    const float yy = q.y * q.y;
    const float zz = q.z * q.z;
    float yx = q.y * q.x;
    float wz = q.w * q.z;
    float zx = q.z * q.x;
    float wy = q.w * q.y;
    const float xx = q.x * q.x;
    const float zy = q.z * q.y;
    const float wx = q.w * q.x;
    const float diag0sum = zz + yy;
    const float m01sum = wz + yx;
    yx = yx - wz;              // m10 sebelum x2
    zx = zx - wy;              // m02 sebelum x2 (s5 = s6 - s7)
    const float diag1sum = zz + xx;
    const float m20sum = wy + (q.z * q.x);
    const float m12sum = zy + wx;
    const float m21 = zy - wx;
    const float diag2sum = yy + xx;
    r[0][0] = std::fma(-diag0sum, 2.0f, 1.0f);   // fmsub: 1 - sum*2
    r[0][1] = m01sum + m01sum;
    r[0][2] = zx + zx;
    r[1][0] = yx + yx;
    r[1][1] = std::fma(-diag1sum, 2.0f, 1.0f);
    r[1][2] = m12sum + m12sum;
    r[2][0] = m20sum + m20sum;
    r[2][1] = m21 + m21;
    r[2][2] = std::fma(-diag2sum, 2.0f, 1.0f);
}

}  // namespace

int NvDifferentMatsf(float (*dst)[4], const float (*src)[4]) {
    // cmp/cset lo: unsigned, ujung rentang = ptr + 0x3c byte.
    const auto d = reinterpret_cast<std::uintptr_t>(dst);
    const auto s = reinterpret_cast<std::uintptr_t>(src);
    const int a = (d + 0x3c < s) ? 1 : 0;
    const int b = (s + 0x3c < d) ? 1 : 0;
    return a | b;
}

void NvCopyMatf(float (*dst)[4], const float (*src)[4]) {
    // Salin per elemen berurutan (aliasing parsial mengikuti urutan ini).
    for (int i = 0; i < 16; ++i) dst[i / 4][i % 4] = src[i / 4][i % 4];
}

void NvExtract3x3Matf(float (*dst)[3], const float (*src)[4]) {
    for (int c = 0; c < 3; ++c)
        for (int r = 0; r < 3; ++r) dst[c][r] = src[c][r];
}

float NvVecLengthf(const float* v) {
    float len2 = v[1] * v[1];
    len2 = std::fma(v[0], v[0], len2);
    len2 = std::fma(v[2], v[2], len2);
    return std::sqrt(len2);
}

void NvNormalizeVecf(float* dst, const float* v) {
    const float len = NvVecLengthf(v);  // urutan sama persis; tanpa epsilon
    dst[0] = v[0] / len;
    dst[1] = v[1] / len;
    dst[2] = v[2] / len;
}

void NvAddVecf(float* dst, const float* a, const float* b) {
    dst[0] = a[0] + b[0];
    dst[1] = a[1] + b[1];
    dst[2] = a[2] + b[2];
}

void NvSubVecf(float* dst, const float* a, const float* b) {
    dst[0] = a[0] - b[0];
    dst[1] = a[1] - b[1];
    dst[2] = a[2] - b[2];
}

void NvCrossProductf(float* dst, const float* a, const float* b) {
    // fnmsub: hasil = produk1 - produk2 (fused), produk2 sudah dibulatkan.
    const float ax = a[0], ay = a[1], az = a[2];
    const float bx = b[0], by = b[1], bz = b[2];
    const float p0 = az * by;
    const float p1 = bz * ax;
    const float p2 = ay * bx;
    dst[0] = std::fma(ay, bz, -p0);
    dst[1] = std::fma(az, bx, -p1);
    dst[2] = std::fma(by, ax, -p2);
}

void NvTransformPointf(float* dst, const float (*m)[4], const float* v) {
    // w' dan 1/w' dari v asli; komponen dibaca ulang sesudah tiap store
    // (perilaku aliasing dst==v sama seperti disassembly).
    float w = v[1] * m[1][3];
    w = std::fma(m[0][3], v[0], w);
    w = std::fma(m[2][3], v[2], w);
    w = m[3][3] + w;
    const float invW = 1.0f / w;
    for (int i = 0; i < 3; ++i) {
        float t = v[1] * m[1][i];
        t = std::fma(v[0], m[0][i], t);
        t = std::fma(v[2], m[2][i], t);
        dst[i] = std::fma(invW, m[3][i], t);  // quirk: hanya translasi / w'
    }
}

void NvTransformHomPointf(float* dst, const float (*m)[4], const float* v) {
    for (int i = 0; i < 4; ++i) {
        float t = m[1][i] * v[1];
        t = std::fma(m[0][i], v[0], t);
        t = std::fma(m[2][i], v[2], t);
        dst[i] = std::fma(m[3][i], v[3], t);
    }
}

void NvTransformVecf(float* dst, const float (*m)[4], const float* v) {
    for (int i = 0; i < 3; ++i) {
        float t = m[1][i] * v[1];
        t = std::fma(m[0][i], v[0], t);
        dst[i] = std::fma(m[2][i], v[2], t);
    }
}

void NvMultMatf(float (*dst)[4], const float (*a)[4], const float (*b)[4]) {
    // Jalur umum (satu-satunya yang tercapai, lihat header). Urutan per
    // elemen: ((a[1][r]*b[c][1] + a[0][r]*b[c][0]) + a[2][r]*b[c][2])
    // + a[3][r]*b[c][3], fused. Semua load sebelum store: aliasing aman.
    float out[4][4];
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r < 4; ++r) {
            float t = a[1][r] * b[c][1];
            t = std::fma(a[0][r], b[c][0], t);
            t = std::fma(a[2][r], b[c][2], t);
            out[c][r] = std::fma(a[3][r], b[c][3], t);
        }
    }
    std::memcpy(dst, out, sizeof(out));
}

void NvInvMatf(float (*dst)[4], const float (*a)[4]) {
    // Jalur umum transkripsi mekanis disassembly (276 instruksi): register
    // s0..s31/w8..w14 dan slot stack stk[] dipertahankan agar urutan
    // operasi float dan pembulatan persis. s0/s29 dimuat sebelum cabang
    // fast-path yang mustahil (a[2][3]==0 && a[2][3]==1).
    // fmsub d,x,y,z = z - x*y; fnmadd d,x,y,z = -x*y - z (semantik ARM).
    const float* aFlat = &a[0][0];
    float* outFlat = &dst[0][0];
    float stk[36] = {};
    float s0 = aFlat[3], s29 = aFlat[7];
    float s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0, s8 = 0,
          s9 = 0, s10 = 0, s11 = 0, s12 = 0, s13 = 0, s14 = 0, s15 = 0,
          s16 = 0, s17 = 0, s18 = 0, s19 = 0, s20 = 0, s21 = 0, s22 = 0,
          s23 = 0, s24 = 0, s25 = 0, s26 = 0, s27 = 0, s28 = 0, s30 = 0,
          s31 = 0;
    float w8 = 0, w9 = 0, w10 = 0, w11 = 0, w12 = 0, w13 = 0, w14 = 0;
    (void)s8; (void)s14;
    s1 = aFlat[10];
    s3 = aFlat[11];
    s11 = aFlat[8];
    s27 = aFlat[9];
    s25 = aFlat[0];
    s20 = aFlat[1];
    s19 = aFlat[2];
    s6 = aFlat[14];
    s17 = aFlat[15];
    s16 = aFlat[12];
    s7 = aFlat[13];
    s2 = aFlat[4];
    s5 = aFlat[5];
    s18 = aFlat[6];
    s10 = s3 * s20;
    s22 = s27 * s19;
    s30 = s1 * s20;
    s13 = s25 * s27;
    s14 = s17 * s22;
    s15 = s10 * s16;
    s24 = s5 * s1;
    s21 = s1 * s29;
    stk[18] = s22;
    stk[19] = s19;
    s23 = s1 * s0;
    s4 = s1;
    s19 = s3 * s19;
    s1 = s18 * s11;
    stk[17] = s0;
    s0 = s11 * s0;
    s10 = std::fma(s6, s10, s14);
    s14 = s30 * s16;
    s15 = std::fma(-s17, s13, -s15);
    s31 = s3 * s2;
    s8 = s25 * s4;
    s13 = std::fma(s13, s6, s14);
    s14 = s16 * s19;
    s28 = std::fma(-s7, s0, s15);
    s15 = s17 * s1;
    stk[15] = s1;
    stk[16] = s4;
    s9 = s4 * s2;
    s4 = s5 * s11;
    s14 = std::fma(s8, s17, s14);
    s10 = std::fma(s7, s23, s10);
    s15 = std::fma(s6, s31, s15);
    s14 = std::fma(s6, s0, s14);
    s0 = std::fma(-s17, s30, s10);
    s30 = s6 * s4;
    s15 = std::fma(s21, s16, s15);
    s1 = s18 * s3;
    stk[8] = s4;
    stk[9] = s19;
    stk[6] = s0;
    s30 = std::fma(s7, s9, s30);
    s0 = std::fma(-s17, s9, s15);
    s9 = s1 * s7;
    s4 = s24;
    stk[13] = s23;
    stk[14] = s21;
    stk[7] = s0;
    s15 = std::fma(s4, s17, s9);
    s0 = s29 * s27;
    s23 = s3;
    s19 = s5;
    s15 = std::fma(s0, s6, s15);
    s24 = s19 * s23;
    stk[11] = s0;
    s0 = std::fma(-s24, s6, s15);
    s9 = s2;
    s5 = stk[19];
    stk[12] = s0;
    s24 = s24 * s16;
    s26 = s27 * s9;
    s0 = s29;
    s10 = s18;
    s24 = std::fma(s17, s26, s24);
    s21 = s0 * s11;
    s2 = s10 * s27;
    s24 = std::fma(s7, s21, s24);
    s30 = std::fma(s2, s16, s30);
    s18 = stk[16];
    s12 = std::fma(-s7, s31, s24);
    s31 = s25 * s23;
    s26 = std::fma(-s6, s26, s30);
    s30 = s11 * s5;
    s22 = std::fma(s31, s7, s28);
    s13 = std::fma(s7, s30, s13);
    s28 = s25 * s10;
    s8 = std::fma(-s8, s7, s13);
    s13 = s25 * s19;
    s24 = s28 * s23;
    stk[10] = s2;
    s25 = s25 * s0;
    s29 = s13 * s18;
    s15 = s24 * s7;
    s2 = s20 * s9;
    s14 = std::fma(-s31, s6, s14);
    s31 = s19;
    s15 = std::fma(s29, s17, s15);
    s19 = s25 * s27;
    s3 = s23 * s2;
    s15 = std::fma(s19, s6, s15);
    s19 = s19 + s3;
    stk[2] = s19;
    s3 = std::fma(s6, s3, s15);
    s19 = stk[9];
    s15 = stk[6];
    s4 = std::fma(-s4, s16, s26);
    stk[9] = s4;
    s26 = s6 * s2;
    s19 = std::fma(-s7, s19, s15);
    stk[5] = s19;
    s19 = stk[7];
    s26 = std::fma(s28, s7, s26);
    s1 = std::fma(-s1, s16, s19);
    s19 = std::fma(-s17, s30, s14);
    stk[7] = s19;
    s19 = stk[8];
    s30 = s20 * s11;
    s4 = std::fma(s17, s30, s22);
    stk[8] = s4;
    s19 = std::fma(-s17, s19, s12);
    s4 = std::fma(-s6, s30, s8);
    s8 = s10 * s20;
    s1 = std::fma(-s6, s21, s1);
    stk[3] = s19;
    stk[4] = s4;
    s12 = s8 * s11;
    stk[6] = s1;
    s1 = s0 * s20;
    s4 = s18;
    s3 = std::fma(s17, s12, s3);
    s22 = s9 * s5;
    s14 = s4 * s1;
    s29 = s29 + s12;
    s12 = s27 * s22;
    s3 = std::fma(s14, s16, s3);
    s20 = stk[17];
    s29 = s29 + s12;
    s3 = std::fma(s17, s12, s3);
    s12 = s31 * s5;
    s21 = s0 * s5;
    s15 = s23 * s12;
    s14 = s14 + s15;
    s3 = std::fma(s16, s15, s3);
    s15 = s11 * s21;
    s18 = s24 + s15;
    s3 = std::fma(s7, s15, s3);
    s15 = s9 * s20;
    s5 = stk[2];
    s0 = s4 * s15;
    s30 = s4;
    s4 = std::fma(s7, s0, s3);
    s3 = s31 * s20;
    s19 = s18 + s0;
    s0 = s11 * s3;
    s9 = s5 + s0;
    s5 = std::fma(s6, s0, s4);
    s4 = s10 * s20;
    s0 = s27 * s4;
    s14 = s14 + s0;
    s0 = std::fma(s16, s0, s5);
    s5 = s13 * s23;
    s0 = std::fma(-s5, s6, s0);
    s5 = s17 * s22;
    s5 = std::fma(s25, s6, s5);
    s5 = std::fma(s16, s4, s5);
    s18 = std::fma(-s17, s28, s5);
    s29 = std::fma(-s28, s27, s29);
    s28 = s28 * s27;
    s5 = std::fma(-s17, s28, s0);
    s28 = s1 * s16;
    s28 = std::fma(s13, s17, s28);
    s28 = std::fma(s7, s15, s28);
    s0 = s30;
    s30 = std::fma(-s0, s25, s19);
    s28 = std::fma(-s7, s25, s28);
    s25 = s0 * s25;
    s24 = s20;
    s5 = std::fma(-s7, s25, s5);
    s20 = s0 * s2;
    s14 = std::fma(-s23, s8, s14);
    s25 = std::fma(-s17, s2, s28);
    s28 = std::fma(-s0, s2, s29);
    s29 = s0;
    s0 = std::fma(-s17, s20, s5);
    s5 = std::fma(-s16, s21, s18);
    s14 = std::fma(-s27, s21, s14);
    s2 = s27 * s21;
    s21 = s7 * s21;
    s26 = std::fma(s16, s12, s26);
    s21 = std::fma(s17, s8, s21);
    s26 = std::fma(-s13, s6, s26);
    s26 = std::fma(-s8, s16, s26);
    s8 = s23 * s8;
    s21 = std::fma(s6, s3, s21);
    s19 = std::fma(-s1, s11, s9);
    s0 = std::fma(-s8, s16, s0);
    s21 = std::fma(-s6, s1, s21);
    s1 = s1 * s11;
    s0 = std::fma(-s6, s1, s0);
    s1 = s23 * s22;
    s0 = std::fma(-s7, s1, s0);
    s1 = s11 * s12;
    s0 = std::fma(-s17, s1, s0);
    s1 = stk[5];
    s20 = s27 * s24;
    s18 = s27 * s15;
    s0 = std::fma(-s16, s2, s0);
    s5 = std::fma(-s6, s15, s5);
    s0 = std::fma(-s6, s18, s0);
    s1 = std::fma(-s6, s20, s1);
    s2 = stk[13];
    s6 = stk[7];
    s18 = stk[3];
    s19 = std::fma(-s27, s15, s19);
    s15 = s23;
    s6 = std::fma(-s16, s2, s6);
    s2 = stk[11];
    s23 = std::fma(-s29, s3, s14);
    s24 = s29 * s3;
    s25 = std::fma(-s16, s3, s25);
    s27 = std::fma(-s2, s16, s18);
    s2 = stk[8];
    s3 = stk[4];
    s0 = std::fma(-s16, s24, s0);
    s18 = std::fma(-s15, s22, s30);
    s20 = std::fma(s16, s20, s2);
    s2 = stk[18];
    s29 = std::fma(-s16, s2, s3);
    s2 = stk[12];
    s3 = stk[10];
    s16 = std::fma(-s13, s15, s19);
    s19 = stk[9];
    s3 = std::fma(-s17, s3, s2);
    s2 = std::fma(-s17, s12, s21);
    s17 = stk[14];
    s21 = std::fma(-s7, s22, s26);
    s22 = s11 * s4;
    s22 = std::fma(-s7, s22, s0);
    s3 = std::fma(-s7, s17, s3);
    s17 = stk[15];
    s0 = std::fma(-s11, s4, s18);
    s0 = s0 / s22;
    w8 = s0;
    s0 = s3 / s22;
    s3 = stk[6];
    s19 = std::fma(-s7, s17, s19);
    s18 = std::fma(-s11, s12, s28);
    s2 = std::fma(-s7, s4, s2);
    s4 = s23 / s22;
    s7 = s20 / s22;
    s17 = s16 / s22;
    s19 = s19 / s22;
    s20 = s29 / s22;
    s21 = s21 / s22;
    s18 = s18 / s22;
    w9 = s4;
    s1 = s1 / s22;
    s2 = s2 / s22;
    s3 = s3 / s22;
    s4 = s6 / s22;
    s5 = s5 / s22;
    s6 = s27 / s22;
    s16 = s25 / s22;
    w10 = s17;
    w12 = s19;
    w11 = s20;
    w13 = s21;
    w14 = s18;
    outFlat[0] = s0;
    outFlat[1] = s1;
    outFlat[2] = s2;
    outFlat[3] = w9;
    outFlat[4] = s3;
    outFlat[5] = s4;
    outFlat[6] = s5;
    outFlat[7] = w8;
    outFlat[8] = s6;
    outFlat[9] = s7;
    outFlat[10] = s16;
    outFlat[11] = w10;
    outFlat[12] = w12;
    outFlat[13] = w11;
    outFlat[14] = w13;
    outFlat[15] = w14;
}

void NvBuildIdentityMatf(float (*m)[4]) {
    ZeroMat(m);
    m[0][0] = m[1][1] = m[2][2] = m[3][3] = 1.0f;
}

void NvBuildTranslateMatf(float (*m)[4], float x, float y, float z) {
    ZeroMat(m);
    m[0][0] = m[1][1] = m[2][2] = m[3][3] = 1.0f;
    m[3][0] = x;
    m[3][1] = y;
    m[3][2] = z;
}

void NvMultTranslateMatf(float (*dst)[4], const float (*a)[4], float x, float y, float z) {
    // dst = a * T: kolom 0..2 salinan a; kolom 3 =
    // ((a[1][r]*y + a[0][r]*x) + a[2][r]*z) + a[3][r] (fadd terakhir).
    float out[4][4];
    std::memcpy(out, a, sizeof(out));
    for (int r = 0; r < 4; ++r) {
        float t = a[1][r] * y;
        t = std::fma(a[0][r], x, t);
        t = std::fma(a[2][r], z, t);
        out[3][r] = a[3][r] + t;
    }
    std::memcpy(dst, out, sizeof(out));
}

void NvBuildScaleMatf(float (*m)[4], float x, float y, float z) {
    ZeroMat(m);
    m[0][0] = x;
    m[1][1] = y;
    m[2][2] = z;
    m[3][3] = 1.0f;
}

void NvMultScaleMatf(float (*dst)[4], const float (*a)[4], float x, float y, float z) {
    // dst = a * S: kolom 0,1,2 diskala x,y,z; kolom 3 salinan.
    float out[4][4];
    const float s[3] = {x, y, z};
    for (int c = 0; c < 3; ++c)
        for (int r = 0; r < 4; ++r) out[c][r] = a[c][r] * s[c];
    for (int r = 0; r < 4; ++r) out[3][r] = a[3][r];
    std::memcpy(dst, out, sizeof(out));
}

void NvBuildRotXRadMatf(float (*m)[4], float angle) {
    const float s = std::sin(angle);  // sinf dipanggil sebelum cosf
    const float c = std::cos(angle);
    ZeroMat(m);
    m[0][0] = 1.0f;
    m[1][1] = c;  m[1][2] = s;
    m[2][1] = -s; m[2][2] = c;
    m[3][3] = 1.0f;
}

void NvBuildRotYRadMatf(float (*m)[4], float angle) {
    const float s = std::sin(angle);
    const float c = std::cos(angle);
    ZeroMat(m);
    m[0][0] = c;  m[0][2] = -s;
    m[1][1] = 1.0f;
    m[2][0] = s;  m[2][2] = c;
    m[3][3] = 1.0f;
}

void NvBuildRotZRadMatf(float (*m)[4], float angle) {
    const float s = std::sin(angle);
    const float c = std::cos(angle);
    ZeroMat(m);
    m[0][0] = c;  m[0][1] = s;
    m[1][0] = -s; m[1][1] = c;
    m[2][2] = 1.0f;
    m[3][3] = 1.0f;
}

void NvMultRotXRadMatf(float (*dst)[4], const float (*a)[4], float angle) {
    // dst = a * Rx; kolom 0,3 salinan. fnmsub: c*a[2][r] - a[1][r]*s.
    const float s = std::sin(angle);
    const float c = std::cos(angle);
    float out[4][4];
    std::memcpy(out, a, sizeof(out));
    for (int r = 0; r < 4; ++r) {
        out[1][r] = std::fma(c, a[1][r], s * a[2][r]);
        out[2][r] = std::fma(c, a[2][r], -(a[1][r] * s));
    }
    std::memcpy(dst, out, sizeof(out));
}

void NvMultRotYRadMatf(float (*dst)[4], const float (*a)[4], float angle) {
    // dst = a * Ry; kolom 1,3 salinan.
    const float s = std::sin(angle);
    const float c = std::cos(angle);
    float out[4][4];
    std::memcpy(out, a, sizeof(out));
    for (int r = 0; r < 4; ++r) {
        out[0][r] = std::fma(c, a[0][r], -(a[2][r] * s));
        out[2][r] = std::fma(s, a[0][r], c * a[2][r]);
    }
    std::memcpy(dst, out, sizeof(out));
}

void NvMultRotZRadMatf(float (*dst)[4], const float (*a)[4], float angle) {
    // dst = a * Rz; kolom 2,3 salinan.
    const float s = std::sin(angle);
    const float c = std::cos(angle);
    float out[4][4];
    std::memcpy(out, a, sizeof(out));
    for (int r = 0; r < 4; ++r) {
        out[0][r] = std::fma(c, a[0][r], s * a[1][r]);
        out[1][r] = std::fma(c, a[1][r], -(a[0][r] * s));
    }
    std::memcpy(dst, out, sizeof(out));
}

void NvBuildRotRadMatf(float (*m)[4], const float* axis, float angle) {
    const Quat q = AxisAngleQuat(axis, angle);
    ZeroMat(m);
    QuatRotMat3(q, m);
    m[3][3] = 1.0f;
}

void NvMultRotRadMatf(float (*dst)[4], const float (*a)[4], const float* axis, float angle) {
    // dst = a * R(axis,angle), dihitung per elemen kolom demi kolom dan
    // a dibaca ulang tiap elemen (aliasing dst==a sama seperti biner).
    // Urutan per elemen: ((a[1][r]*R[c][1]) + a[0][r]*R[c][0]) + a[2][r]*R[c][2]
    // dengan R dari QuatRotMat3; TERAMATI koefisien R dihitung dengan
    // urutan yang sama seperti BuildRotRad.
    const Quat q = AxisAngleQuat(axis, angle);
    float rot[4][4] = {};
    QuatRotMat3(q, rot);
    for (int c = 0; c < 3; ++c) {
        for (int r = 0; r < 4; ++r) {
            float t = a[1][r] * rot[c][1];
            t = std::fma(a[0][r], rot[c][0], t);
            dst[c][r] = std::fma(a[2][r], rot[c][2], t);
        }
    }
    for (int r = 0; r < 4; ++r) dst[3][r] = a[3][r];
}

// Varian derajat: angle * kDegToRad lalu rumus radian yang sama persis
// (TERAMATI badan fungsi identik, +12 byte untuk konversi; BuildRotDeg/
// MultRotDeg adalah tail-call ke versi radian sesudah konversi).
void NvBuildRotXDegMatf(float (*m)[4], float angleDeg) { NvBuildRotXRadMatf(m, angleDeg * kDegToRad); }
void NvBuildRotYDegMatf(float (*m)[4], float angleDeg) { NvBuildRotYRadMatf(m, angleDeg * kDegToRad); }
void NvBuildRotZDegMatf(float (*m)[4], float angleDeg) { NvBuildRotZRadMatf(m, angleDeg * kDegToRad); }
void NvMultRotXDegMatf(float (*dst)[4], const float (*a)[4], float angleDeg) { NvMultRotXRadMatf(dst, a, angleDeg * kDegToRad); }
void NvMultRotYDegMatf(float (*dst)[4], const float (*a)[4], float angleDeg) { NvMultRotYRadMatf(dst, a, angleDeg * kDegToRad); }
void NvMultRotZDegMatf(float (*dst)[4], const float (*a)[4], float angleDeg) { NvMultRotZRadMatf(dst, a, angleDeg * kDegToRad); }
void NvBuildRotDegMatf(float (*m)[4], const float* axis, float angleDeg) { NvBuildRotRadMatf(m, axis, angleDeg * kDegToRad); }
void NvMultRotDegMatf(float (*dst)[4], const float (*a)[4], const float* axis, float angleDeg) { NvMultRotRadMatf(dst, a, axis, angleDeg * kDegToRad); }

void NvBuildLookatMatf(float (*m)[4], const float* eye, const float* center, const float* up) {
    // f = normalize(eye - center), urutan len2: y*y + x*x + z*z fused.
    float fx = eye[0] - center[0];
    float fy = eye[1] - center[1];
    float fz = eye[2] - center[2];
    float len2 = fy * fy;
    len2 = std::fma(fx, fx, len2);
    len2 = std::fma(fz, fz, len2);
    const float flen = std::sqrt(len2);
    fz = fz / flen;
    fx = fx / flen;
    fy = fy / flen;
    // r = up x f (fnmsub), lalu dinormalisasi; len2: ry*ry + rx*rx + rz*rz.
    float rx = std::fma(up[1], fz, -(up[2] * fy));
    float ry = std::fma(up[2], fx, -(up[0] * fz));
    float rz = std::fma(up[0], fy, -(up[1] * fx));
    float rlen2 = ry * ry;
    rlen2 = std::fma(rx, rx, rlen2);
    rlen2 = std::fma(rz, rz, rlen2);
    const float rlen = std::sqrt(rlen2);
    rx = rx / rlen;
    ry = ry / rlen;
    rz = rz / rlen;
    // u = f x r (fnmsub), TIDAK dinormalisasi ulang.
    const float ux = std::fma(fy, rz, -(fz * ry));
    const float uy = std::fma(fz, rx, -(fx * rz));
    const float uz = std::fma(fx, ry, -(fy * rx));
    ZeroMat(m);
    m[0][0] = rx; m[0][1] = ux; m[0][2] = fx;
    m[1][0] = ry; m[1][1] = uy; m[1][2] = fy;
    m[2][0] = rz; m[2][1] = uz; m[2][2] = fz;
    // Translasi dibaca dari eye sesudah store kolom (aliasing eye==m sama
    // seperti biner): ((-(rx*ex) - ry*ey) - rz*ez) fused bertahap.
    float t = ry * eye[1];
    t = std::fma(-rx, eye[0], -t);
    m[3][0] = std::fma(-rz, eye[2], t);
    t = uy * eye[1];
    t = std::fma(-ux, eye[0], -t);
    m[3][1] = std::fma(-uz, eye[2], t);
    t = fy * eye[1];
    t = std::fma(-fx, eye[0], -t);
    m[3][2] = std::fma(-fz, eye[2], t);
    m[3][3] = 1.0f;
}

void NvBuildFrustumMatf(float (*m)[4], float left, float right, float bottom, float top,
                        float nearPlane, float farPlane) {
    const float twoNear = nearPlane + nearPlane;
    const float width = right - left;
    const float height = top - bottom;
    const float depth = farPlane - nearPlane;
    ZeroMat(m);
    m[0][0] = twoNear / width;
    m[1][1] = twoNear / height;
    m[2][0] = (left + right) / width;
    m[2][1] = (bottom + top) / height;
    m[2][2] = -(nearPlane + farPlane) / depth;
    m[2][3] = -1.0f;
    m[3][2] = -((farPlane + farPlane) * nearPlane) / depth;  // fnmul lalu fdiv
    // m[3][3] = 0
}

void NvBuildOrtho2Matf(float (*m)[4], float left, float right, float bottom, float top) {
    const float width = right - left;
    const float height = top - bottom;
    ZeroMat(m);
    m[0][0] = 2.0f / width;
    m[1][1] = 2.0f / height;
    m[2][2] = 1.0f;
    m[3][0] = -(left + right) / width;
    m[3][1] = -(bottom + top) / height;
    m[3][3] = 1.0f;
}

void NvBuildOrthoMatf(float (*m)[4], float left, float right, float bottom, float top,
                      float nearPlane, float farPlane) {
    const float width = right - left;
    const float height = top - bottom;
    const float depth = farPlane - nearPlane;
    ZeroMat(m);
    m[0][0] = 2.0f / width;
    m[1][1] = 2.0f / height;
    m[2][2] = -2.0f / depth;
    m[3][0] = -(left + right) / width;
    m[3][1] = -(bottom + top) / height;
    m[3][2] = -(nearPlane + farPlane) / depth;
    m[3][3] = 1.0f;
}
