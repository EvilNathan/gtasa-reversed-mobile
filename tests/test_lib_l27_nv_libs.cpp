// Tes host chunk L27_nv_libs (nv_matrix.cpp). Nilai konkret dihitung
// tangan dari rumus disassembly; toleransi 1e-5 kecuali disebut eksak.
#include <cmath>
#include <cstdio>

#include "../source/library/nv_libs/L27NvMatrix.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define NEAR(a, b) (std::fabs((a) - (b)) < 1e-5f)

int main() {
    float a[4][4], b[4][4], c[4][4];

    // NvDifferentMatsf: cek overlap pointer, bukan isi.
    CHECK(NvDifferentMatsf(a, b) == 1);
    CHECK(NvDifferentMatsf(a, a) == 0);
    float buf[32];
    CHECK(NvDifferentMatsf(reinterpret_cast<float (*)[4]>(buf),
                           reinterpret_cast<float (*)[4]>(buf + 16)) == 1);
    CHECK(NvDifferentMatsf(reinterpret_cast<float (*)[4]>(buf),
                           reinterpret_cast<float (*)[4]>(buf + 15)) == 0);

    // Build/Copy/Extract.
    NvBuildTranslateMatf(a, 1.0f, 2.0f, 3.0f);
    CHECK(a[0][0] == 1 && a[1][1] == 1 && a[2][2] == 1 && a[3][3] == 1);
    CHECK(a[3][0] == 1 && a[3][1] == 2 && a[3][2] == 3 && a[0][1] == 0);
    NvCopyMatf(b, a);
    CHECK(b[3][2] == 3 && b[2][2] == 1);
    float m3[3][3];
    NvExtract3x3Matf(m3, a);
    CHECK(m3[0][0] == 1 && m3[1][1] == 1 && m3[2][2] == 1 && m3[0][1] == 0);
    NvBuildIdentityMatf(c);
    CHECK(c[0][0] == 1 && c[3][3] == 1 && c[3][0] == 0);
    NvBuildScaleMatf(c, 2.0f, 3.0f, 4.0f);
    CHECK(c[0][0] == 2 && c[1][1] == 3 && c[2][2] == 4 && c[3][3] == 1);

    // Vektor.
    const float v1[3] = {3.0f, 4.0f, 12.0f};
    CHECK(NEAR(NvVecLengthf(v1), 13.0f));
    float out3[3];
    NvNormalizeVecf(out3, v1);
    CHECK(NEAR(out3[0], 3.0f / 13) && NEAR(out3[1], 4.0f / 13) && NEAR(out3[2], 12.0f / 13));
    const float v2[3] = {1.0f, 2.0f, 3.0f}, v3[3] = {4.0f, 5.0f, 6.0f};
    NvAddVecf(out3, v2, v3);
    CHECK(out3[0] == 5 && out3[1] == 7 && out3[2] == 9);
    NvSubVecf(out3, v3, v2);
    CHECK(out3[0] == 3 && out3[1] == 3 && out3[2] == 3);
    NvCrossProductf(out3, v2, v3);
    CHECK(out3[0] == -3 && out3[1] == 6 && out3[2] == -3);

    // Transform: translasi (10,20,30), m[3][3]=2 -> w'=2.
    NvBuildTranslateMatf(a, 10.0f, 20.0f, 30.0f);
    a[3][3] = 2.0f;
    const float p[3] = {1.0f, 2.0f, 3.0f};
    NvTransformVecf(out3, a, p);
    CHECK(out3[0] == 1 && out3[1] == 2 && out3[2] == 3);
    float out4[4];
    const float p4[4] = {1.0f, 2.0f, 3.0f, 1.0f};
    NvTransformHomPointf(out4, a, p4);
    CHECK(out4[0] == 11 && out4[1] == 22 && out4[2] == 33 && out4[3] == 2);
    // Quirk TERAMATI: hanya translasi yang dikali 1/w' -> (1+5, 2+10, 3+15).
    NvTransformPointf(out3, a, p);
    CHECK(out3[0] == 6 && out3[1] == 12 && out3[2] == 18);

    // MultMat: T(1,2,3) * S(2,3,4) dan sebaliknya.
    NvBuildTranslateMatf(a, 1.0f, 2.0f, 3.0f);
    NvBuildScaleMatf(b, 2.0f, 3.0f, 4.0f);
    NvMultMatf(c, a, b);
    CHECK(c[0][0] == 2 && c[1][1] == 3 && c[2][2] == 4);
    CHECK(c[3][0] == 1 && c[3][1] == 2 && c[3][2] == 3 && c[3][3] == 1);
    NvMultMatf(c, b, a);
    CHECK(c[3][0] == 2 && c[3][1] == 6 && c[3][2] == 12);
    // In-place aman (semua load sebelum store).
    NvMultMatf(a, a, b);
    CHECK(a[0][0] == 2 && a[3][0] == 1);

    // InvMat konkret: diag(2,4,5) + translasi(1,2,3).
    NvBuildScaleMatf(a, 2.0f, 4.0f, 5.0f);
    a[3][0] = 1.0f; a[3][1] = 2.0f; a[3][2] = 3.0f;
    NvInvMatf(b, a);
    CHECK(NEAR(b[0][0], 0.5f) && NEAR(b[1][1], 0.25f) && NEAR(b[2][2], 0.2f));
    CHECK(NEAR(b[3][0], -0.5f) && NEAR(b[3][1], -0.5f) && NEAR(b[3][2], -0.6f));
    CHECK(NEAR(b[3][3], 1.0f) && NEAR(b[0][1], 0.0f));
    // Matriks umum: a * inv(a) = I.
    float g[4][4] = {{2, 0, 1, 0}, {1, 3, 0, 0}, {0, 1, 2, 0}, {5, -2, 3, 1}};
    float gi[4][4], prod[4][4];
    NvInvMatf(gi, g);
    NvMultMatf(prod, g, gi);
    for (int col = 0; col < 4; ++col)
        for (int row = 0; row < 4; ++row)
            CHECK(NEAR(prod[col][row], col == row ? 1.0f : 0.0f));

    // MultTranslate / MultScale.
    NvBuildScaleMatf(a, 2.0f, 3.0f, 4.0f);
    NvMultTranslateMatf(b, a, 1.0f, 1.0f, 1.0f);
    CHECK(b[3][0] == 2 && b[3][1] == 3 && b[3][2] == 4 && b[0][0] == 2);
    NvBuildTranslateMatf(a, 1.0f, 2.0f, 3.0f);
    NvMultScaleMatf(b, a, 2.0f, 3.0f, 4.0f);
    CHECK(b[0][0] == 2 && b[1][1] == 3 && b[2][2] == 4);
    CHECK(b[3][0] == 1 && b[3][1] == 2 && b[3][2] == 3);

    // Rotasi sumbu 90 derajat (radian dan derajat).
    const float kHalfPi = 1.5707963267948966f;
    NvBuildRotXRadMatf(a, kHalfPi);
    CHECK(NEAR(a[1][1], 0) && NEAR(a[1][2], 1) && NEAR(a[2][1], -1) && NEAR(a[2][2], 0));
    NvBuildRotYRadMatf(a, kHalfPi);
    CHECK(NEAR(a[0][0], 0) && NEAR(a[0][2], -1) && NEAR(a[2][0], 1) && NEAR(a[2][2], 0));
    NvBuildRotZDegMatf(a, 90.0f);
    CHECK(NEAR(a[0][0], 0) && NEAR(a[0][1], 1) && NEAR(a[1][0], -1) && NEAR(a[1][1], 0));
    NvBuildRotXDegMatf(a, 90.0f);
    CHECK(NEAR(a[1][2], 1) && NEAR(a[2][1], -1));
    NvBuildRotYDegMatf(a, 90.0f);
    CHECK(NEAR(a[0][2], -1) && NEAR(a[2][0], 1));
    NvBuildRotZRadMatf(a, kHalfPi);
    CHECK(NEAR(a[0][1], 1) && NEAR(a[1][0], -1));

    // MultRot dari identitas = BuildRot; dari translasi kolom 3 utuh.
    NvBuildIdentityMatf(a);
    NvMultRotXRadMatf(b, a, kHalfPi);
    CHECK(NEAR(b[1][2], 1) && NEAR(b[2][1], -1));
    NvMultRotYRadMatf(b, a, kHalfPi);
    CHECK(NEAR(b[2][0], 1) && NEAR(b[0][2], -1));
    NvMultRotZRadMatf(b, a, kHalfPi);
    CHECK(NEAR(b[0][1], 1) && NEAR(b[1][0], -1));
    NvMultRotXDegMatf(b, a, 90.0f);
    CHECK(NEAR(b[1][2], 1));
    NvMultRotYDegMatf(b, a, 90.0f);
    CHECK(NEAR(b[2][0], 1));
    NvMultRotZDegMatf(b, a, 90.0f);
    CHECK(NEAR(b[0][1], 1));

    // Sumbu-sudut: sumbu z 90 derajat = RotZ; sumbu nol/tiny = identitas.
    const float zAxis[3] = {0.0f, 0.0f, 2.0f};  // tak ternormalisasi
    NvBuildRotRadMatf(a, zAxis, kHalfPi);
    CHECK(NEAR(a[0][0], 0) && NEAR(a[0][1], 1) && NEAR(a[1][0], -1) && NEAR(a[1][1], 0));
    CHECK(NEAR(a[2][2], 1) && NEAR(a[3][3], 1));
    NvBuildRotDegMatf(a, zAxis, 90.0f);
    CHECK(NEAR(a[0][1], 1) && NEAR(a[1][0], -1));
    const float zeroAxis[3] = {0.0f, 0.0f, 0.0f};
    NvBuildRotRadMatf(a, zeroAxis, 1.0f);
    CHECK(a[0][0] == 1 && a[1][1] == 1 && a[2][2] == 1 && a[0][1] == 0);
    NvBuildTranslateMatf(a, 7.0f, 8.0f, 9.0f);
    NvMultRotRadMatf(b, a, zeroAxis, 1.0f);
    CHECK(b[0][0] == 1 && b[3][0] == 7 && b[3][1] == 8 && b[3][2] == 9);
    NvBuildIdentityMatf(a);
    NvMultRotRadMatf(b, a, zAxis, kHalfPi);
    CHECK(NEAR(b[0][1], 1) && NEAR(b[1][0], -1));
    NvMultRotDegMatf(b, a, zAxis, 90.0f);
    CHECK(NEAR(b[0][1], 1) && NEAR(b[1][0], -1));

    // Lookat: eye (0,0,5) ke origin, up +y -> rotasi identitas, t=(0,0,-5).
    const float eye[3] = {0.0f, 0.0f, 5.0f};
    const float center[3] = {0.0f, 0.0f, 0.0f};
    const float up[3] = {0.0f, 1.0f, 0.0f};
    NvBuildLookatMatf(a, eye, center, up);
    CHECK(NEAR(a[0][0], 1) && NEAR(a[1][1], 1) && NEAR(a[2][2], 1));
    CHECK(NEAR(a[3][0], 0) && NEAR(a[3][1], 0) && NEAR(a[3][2], -5));
    CHECK(NEAR(a[3][3], 1) && NEAR(a[0][3], 0));

    // Frustum simetris n=1 f=11.
    NvBuildFrustumMatf(a, -1.0f, 1.0f, -1.0f, 1.0f, 1.0f, 11.0f);
    CHECK(NEAR(a[0][0], 1) && NEAR(a[1][1], 1) && NEAR(a[2][0], 0) && NEAR(a[2][1], 0));
    CHECK(NEAR(a[2][2], -1.2f) && NEAR(a[2][3], -1) && NEAR(a[3][2], -2.2f) && a[3][3] == 0);

    // Ortho2 / Ortho.
    NvBuildOrtho2Matf(a, 0.0f, 2.0f, 0.0f, 4.0f);
    CHECK(NEAR(a[0][0], 1) && NEAR(a[1][1], 0.5f) && NEAR(a[2][2], 1));
    CHECK(NEAR(a[3][0], -1) && NEAR(a[3][1], -1) && NEAR(a[3][2], 0) && NEAR(a[3][3], 1));
    NvBuildOrthoMatf(a, 0.0f, 2.0f, 0.0f, 4.0f, 1.0f, 11.0f);
    CHECK(NEAR(a[0][0], 1) && NEAR(a[1][1], 0.5f) && NEAR(a[2][2], -0.2f));
    CHECK(NEAR(a[3][0], -1) && NEAR(a[3][1], -1) && NEAR(a[3][2], -1.2f) && NEAR(a[3][3], 1));

    if (failures == 0) std::printf("test_lib_l27_nv_libs: OK\n");
    return failures ? 1 : 0;
}
