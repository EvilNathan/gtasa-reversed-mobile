// L27NvMatrix.h — chunk L27_nv_libs (38 fungsi)
// Sumber: nv_math/nv_matrix.cpp (NVIDIA nv math) di libGTASA.so
// SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355
// Status: reversed (belum verified di perangkat).
//
// Konvensi layout TERAMATI dari disassembly: matriks float[4][4] disimpan
// column-major, m[kolom][baris]; translasi di m[3][0..2]. Semua urutan
// operasi float (termasuk kontraksi fmadd/fmsub/fnmsub) mengikuti
// disassembly; std::fma dipakai untuk instruksi fused tersebut.
#pragma once

// Mengembalikan 1 bila rentang [m, m+0x3c] kedua matriks tidak tumpang
// tindih (perbandingan pointer unsigned), selain itu 0. TERAMATI: ini cek
// aliasing, BUKAN perbandingan isi matriks. Tipe return int dari DWARF.
int NvDifferentMatsf(float (*dst)[4], const float (*src)[4]);
void NvCopyMatf(float (*dst)[4], const float (*src)[4]);
void NvExtract3x3Matf(float (*dst)[3], const float (*src)[4]);

float NvVecLengthf(const float* v);
void NvNormalizeVecf(float* dst, const float* v);
void NvAddVecf(float* dst, const float* a, const float* b);
void NvSubVecf(float* dst, const float* a, const float* b);
void NvCrossProductf(float* dst, const float* a, const float* b);

// out[i] = m[0][i]*x + m[1][i]*y + m[2][i]*z + (1/w')*m[3][i],
// w' = m[0][3]*x + m[1][3]*y + m[2][3]*z + m[3][3]. TERAMATI quirk:
// hanya suku translasi yang dikali 1/w', bukan seluruh hasil dibagi w'.
void NvTransformPointf(float* dst, const float (*m)[4], const float* v);
void NvTransformHomPointf(float* dst, const float (*m)[4], const float* v);
void NvTransformVecf(float* dst, const float (*m)[4], const float* v);

// dst = a * b (column-major). TERAMATI: cek fast-path affine di biner
// mustahil terpenuhi (m[2][3]==0 && m[2][3]==1), jalur umum selalu jalan.
void NvMultMatf(float (*dst)[4], const float (*a)[4], const float (*b)[4]);
// dst = invers a (adjugate/determinan, fdiv per elemen, tanpa cek
// singular/epsilon). Fast-path affine sama mustahilnya seperti MultMat.
void NvInvMatf(float (*dst)[4], const float (*a)[4]);

void NvBuildIdentityMatf(float (*m)[4]);
void NvBuildTranslateMatf(float (*m)[4], float x, float y, float z);
void NvMultTranslateMatf(float (*dst)[4], const float (*a)[4], float x, float y, float z);
void NvBuildScaleMatf(float (*m)[4], float x, float y, float z);
void NvMultScaleMatf(float (*dst)[4], const float (*a)[4], float x, float y, float z);

void NvBuildRotXRadMatf(float (*m)[4], float angle);
void NvBuildRotYRadMatf(float (*m)[4], float angle);
void NvBuildRotZRadMatf(float (*m)[4], float angle);
void NvMultRotXRadMatf(float (*dst)[4], const float (*a)[4], float angle);
void NvMultRotYRadMatf(float (*dst)[4], const float (*a)[4], float angle);
void NvMultRotZRadMatf(float (*dst)[4], const float (*a)[4], float angle);

// Rotasi sumbu-sudut via quaternion setengah sudut. TERAMATI: bila
// panjang sumbu <= FLT_EPSILON (1.1920928955078125e-07f), quaternion
// (0,0,0,1) dipakai sehingga hasilnya identitas (Build) / salinan a (Mult).
void NvBuildRotRadMatf(float (*m)[4], const float* axis, float angle);
void NvMultRotRadMatf(float (*dst)[4], const float (*a)[4], const float* axis, float angle);

void NvBuildRotXDegMatf(float (*m)[4], float angleDeg);
void NvBuildRotYDegMatf(float (*m)[4], float angleDeg);
void NvBuildRotZDegMatf(float (*m)[4], float angleDeg);
void NvMultRotXDegMatf(float (*dst)[4], const float (*a)[4], float angleDeg);
void NvMultRotYDegMatf(float (*dst)[4], const float (*a)[4], float angleDeg);
void NvMultRotZDegMatf(float (*dst)[4], const float (*a)[4], float angleDeg);
void NvBuildRotDegMatf(float (*m)[4], const float* axis, float angleDeg);
void NvMultRotDegMatf(float (*dst)[4], const float (*a)[4], const float* axis, float angleDeg);

// f = normalize(eye-center), r = normalize(up x f), u = f x r;
// kolom-kolom (r,u,f), translasi -dot(r,eye), -dot(u,eye), -dot(f,eye).
// Tanpa cek epsilon. Nama parameter INFERENSI dari rumus.
void NvBuildLookatMatf(float (*m)[4], const float* eye, const float* center, const float* up);
// Nama parameter INFERENSI dari rumus frustum/ortho standar OpenGL.
void NvBuildFrustumMatf(float (*m)[4], float left, float right, float bottom, float top, float nearPlane, float farPlane);
void NvBuildOrtho2Matf(float (*m)[4], float left, float right, float bottom, float top);
void NvBuildOrthoMatf(float (*m)[4], float left, float right, float bottom, float top, float nearPlane, float farPlane);
