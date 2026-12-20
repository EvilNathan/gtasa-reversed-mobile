#!/usr/bin/env python3
"""Generator tabel perekam GL/EGL (batch18, terintegrasi batch19).

Basis: proposals/batch14/infra-cd.md §5. Inventarisasi TERAMATI
2026-12-19 di host (HEAD 39de363):
  llvm-nm -D -u libGTASA.so (samptest arm64, sha256 ab39a4ce...)
  llvm-nm -D -u device-test/build/lib/arm64-v8a/libdtrev.so
Keduanya tepat 74 import gl*/egl* dan daftarnya IDENTIK; readelf
menunjukkan 74 relokasi GOT per DSO. Tiga entry point lagi hanya
dicapai lewat eglGetProcAddress (string di kedua DSO + source rev):
glAlphaFuncQCOM, eglGetSystemTimeNV, eglGetSystemTimeFrequencyNV.
Total permukaan perekam = 77.

Signature di bawah mengikuti prototipe NDK GLES2/gl2.h + EGL/egl.h
(ketujuh puluh empat nama terverifikasi ada di header itu); tipe
ditulis ulang dengan typedef lokal agar draft .cpp bisa
syntax-check di host tanpa header GLES. Ukuran tipe sama dengan
GLES2: GLenum/GLuint/GLbitfield=u32, GLint/GLsizei=i32,
GLboolean=u8, GLfloat=f32, GLsizeiptr/GLintptr=intptr_t.

Pemakaian:
  gl_recorder_gen.py --check-orig <file daftar undef orig> \
                     --check-rev  <file daftar undef rev>
      Gagal (exit 1) bila tabel != import gl*/egl* salah satu DSO.
      Ini penjaga kelengkapan: import GL baru di build berikutnya
      tidak boleh lolos tanpa klasifikasi.
  gl_recorder_gen.py --emit-header native/gl_recorder.h
  gl_recorder_gen.py --check-header native/gl_recorder.h
      Gagal (exit 1) bila header != hasil generator (stale /
      edit tangan). Dipakai build_apk.sh sebagai penjaga.
  gl_recorder_gen.py --emit-cpp <path>  (alias lama --emit-header)
  gl_recorder_gen.py --md-table   (tabel klasifikasi untuk .md)
"""
import argparse
import sys
from collections import Counter

# fmt argumen: u=u32 hex, i=i32 des, f=f32 bit-pattern,
# h:<kind>=handle (dinormalisasi ordinal alokasi), s=string C,
# p=pointer mentah (token null/offset; isi tidak dibaca)
# Kategori pola argumen utama (satu per fungsi; tumpang tindih
# dicatat di kolom catatan tabel .md, bukan di sini).
# (nama, kategori, return, [(tipe, arg, fmt), ...])
E = [
    # --- EGL (3) ---
    ("eglGetDisplay", "EGL", "void*", [("int32_t", "display_id", "i")]),
    ("eglGetProcAddress", "EGL", "void*", [("const char*", "procname", "s")]),
    ("eglQueryString", "EGL", "const char*",
     [("void*", "dpy", "p"), ("int32_t", "name", "i")]),
    # --- skalar murni, void (24) ---
    ("glActiveTexture", "SKALAR", "void", [("uint32_t", "texture", "u")]),
    ("glBlendFunc", "SKALAR", "void",
     [("uint32_t", "sfactor", "u"), ("uint32_t", "dfactor", "u")]),
    ("glBlendFuncSeparate", "SKALAR", "void",
     [("uint32_t", "srcRGB", "u"), ("uint32_t", "dstRGB", "u"),
      ("uint32_t", "srcAlpha", "u"), ("uint32_t", "dstAlpha", "u")]),
    ("glClear", "SKALAR", "void", [("uint32_t", "mask", "u")]),
    ("glClearColor", "SKALAR", "void",
     [("float", "red", "f"), ("float", "green", "f"),
      ("float", "blue", "f"), ("float", "alpha", "f")]),
    ("glClearDepthf", "SKALAR", "void", [("float", "d", "f")]),
    ("glClearStencil", "SKALAR", "void", [("int32_t", "s", "i")]),
    ("glCullFace", "SKALAR", "void", [("uint32_t", "mode", "u")]),
    ("glDepthFunc", "SKALAR", "void", [("uint32_t", "func", "u")]),
    ("glDepthMask", "SKALAR", "void", [("unsigned char", "flag", "u")]),
    ("glDisable", "SKALAR", "void", [("uint32_t", "cap", "u")]),
    ("glDisableVertexAttribArray", "SKALAR", "void",
     [("uint32_t", "index", "u")]),
    ("glDrawArrays", "SKALAR", "void",
     [("uint32_t", "mode", "u"), ("int32_t", "first", "i"),
      ("int32_t", "count", "i")]),
    ("glEnable", "SKALAR", "void", [("uint32_t", "cap", "u")]),
    ("glEnableVertexAttribArray", "SKALAR", "void",
     [("uint32_t", "index", "u")]),
    ("glFrontFace", "SKALAR", "void", [("uint32_t", "mode", "u")]),
    ("glHint", "SKALAR", "void",
     [("uint32_t", "target", "u"), ("uint32_t", "mode", "u")]),
    ("glPolygonOffset", "SKALAR", "void",
     [("float", "factor", "f"), ("float", "units", "f")]),
    ("glRenderbufferStorage", "SKALAR", "void",
     [("uint32_t", "target", "u"), ("uint32_t", "internalformat", "u"),
      ("int32_t", "width", "i"), ("int32_t", "height", "i")]),
    ("glScissor", "SKALAR", "void",
     [("int32_t", "x", "i"), ("int32_t", "y", "i"),
      ("int32_t", "width", "i"), ("int32_t", "height", "i")]),
    ("glTexParameterf", "SKALAR", "void",
     [("uint32_t", "target", "u"), ("uint32_t", "pname", "u"),
      ("float", "param", "f")]),
    ("glTexParameteri", "SKALAR", "void",
     [("uint32_t", "target", "u"), ("uint32_t", "pname", "u"),
      ("int32_t", "param", "i")]),
    ("glUniform1i", "SKALAR", "void",
     [("int32_t", "location", "i"), ("int32_t", "v0", "i")]),
    ("glViewport", "SKALAR", "void",
     [("int32_t", "x", "i"), ("int32_t", "y", "i"),
      ("int32_t", "width", "i"), ("int32_t", "height", "i")]),
    # --- handle masuk, void (12) ---
    ("glAttachShader", "HANDLE_IN", "void",
     [("uint32_t", "program", "h:program"),
      ("uint32_t", "shader", "h:shader")]),
    ("glBindBuffer", "HANDLE_IN", "void",
     [("uint32_t", "target", "u"), ("uint32_t", "buffer", "h:buffer")]),
    ("glBindFramebuffer", "HANDLE_IN", "void",
     [("uint32_t", "target", "u"),
      ("uint32_t", "framebuffer", "h:framebuffer")]),
    ("glBindRenderbuffer", "HANDLE_IN", "void",
     [("uint32_t", "target", "u"),
      ("uint32_t", "renderbuffer", "h:renderbuffer")]),
    ("glBindTexture", "HANDLE_IN", "void",
     [("uint32_t", "target", "u"), ("uint32_t", "texture", "h:texture")]),
    ("glCompileShader", "HANDLE_IN", "void",
     [("uint32_t", "shader", "h:shader")]),
    ("glDeleteProgram", "HANDLE_IN", "void",
     [("uint32_t", "program", "h:program")]),
    ("glDeleteShader", "HANDLE_IN", "void",
     [("uint32_t", "shader", "h:shader")]),
    ("glFramebufferRenderbuffer", "HANDLE_IN", "void",
     [("uint32_t", "target", "u"), ("uint32_t", "attachment", "u"),
      ("uint32_t", "renderbuffertarget", "u"),
      ("uint32_t", "renderbuffer", "h:renderbuffer")]),
    ("glFramebufferTexture2D", "HANDLE_IN", "void",
     [("uint32_t", "target", "u"), ("uint32_t", "attachment", "u"),
      ("uint32_t", "textarget", "u"), ("uint32_t", "texture", "h:texture"),
      ("int32_t", "level", "i")]),
    ("glLinkProgram", "HANDLE_IN", "void",
     [("uint32_t", "program", "h:program")]),
    ("glUseProgram", "HANDLE_IN", "void",
     [("uint32_t", "program", "h:program")]),
    # --- handle keluar (6): Gen* menulis array, Create* return ---
    ("glCreateProgram", "HANDLE_OUT", "uint32_t", []),
    ("glCreateShader", "HANDLE_OUT", "uint32_t",
     [("uint32_t", "type", "u")]),
    ("glGenBuffers", "HANDLE_OUT", "void",
     [("int32_t", "n", "i"), ("uint32_t*", "buffers", "out:buffer")]),
    ("glGenFramebuffers", "HANDLE_OUT", "void",
     [("int32_t", "n", "i"),
      ("uint32_t*", "framebuffers", "out:framebuffer")]),
    ("glGenRenderbuffers", "HANDLE_OUT", "void",
     [("int32_t", "n", "i"),
      ("uint32_t*", "renderbuffers", "out:renderbuffer")]),
    ("glGenTextures", "HANDLE_OUT", "void",
     [("int32_t", "n", "i"), ("uint32_t*", "textures", "out:texture")]),
    # --- hapus handle array (4) ---
    ("glDeleteBuffers", "HANDLE_DELARR", "void",
     [("int32_t", "n", "i"),
      ("const uint32_t*", "buffers", "del:buffer")]),
    ("glDeleteFramebuffers", "HANDLE_DELARR", "void",
     [("int32_t", "n", "i"),
      ("const uint32_t*", "framebuffers", "del:framebuffer")]),
    ("glDeleteRenderbuffers", "HANDLE_DELARR", "void",
     [("int32_t", "n", "i"),
      ("const uint32_t*", "renderbuffers", "del:renderbuffer")]),
    ("glDeleteTextures", "HANDLE_DELARR", "void",
     [("int32_t", "n", "i"),
      ("const uint32_t*", "textures", "del:texture")]),
    # --- buffer masuk: isi di-hash, panjang dari argumen (10) ---
    ("glBufferData", "BUFFER_IN", "void",
     [("uint32_t", "target", "u"), ("intptr_t", "size", "i"),
      ("const void*", "data", "buf:size"), ("uint32_t", "usage", "u")]),
    ("glCompressedTexImage2D", "BUFFER_IN", "void",
     [("uint32_t", "target", "u"), ("int32_t", "level", "i"),
      ("uint32_t", "internalformat", "u"), ("int32_t", "width", "i"),
      ("int32_t", "height", "i"), ("int32_t", "border", "i"),
      ("int32_t", "imageSize", "i"),
      ("const void*", "data", "buf:imageSize")]),
    ("glTexImage2D", "BUFFER_IN", "void",
     [("uint32_t", "target", "u"), ("int32_t", "level", "i"),
      ("int32_t", "internalformat", "i"), ("int32_t", "width", "i"),
      ("int32_t", "height", "i"), ("int32_t", "border", "i"),
      ("uint32_t", "format", "u"), ("uint32_t", "type", "u"),
      ("const void*", "pixels", "texbuf")]),
    ("glUniform1fv", "BUFFER_IN", "void",
     [("int32_t", "location", "i"), ("int32_t", "count", "i"),
      ("const float*", "value", "buf:count*4")]),
    ("glUniform2fv", "BUFFER_IN", "void",
     [("int32_t", "location", "i"), ("int32_t", "count", "i"),
      ("const float*", "value", "buf:count*8")]),
    ("glUniform3fv", "BUFFER_IN", "void",
     [("int32_t", "location", "i"), ("int32_t", "count", "i"),
      ("const float*", "value", "buf:count*12")]),
    ("glUniform4fv", "BUFFER_IN", "void",
     [("int32_t", "location", "i"), ("int32_t", "count", "i"),
      ("const float*", "value", "buf:count*16")]),
    ("glUniformMatrix3fv", "BUFFER_IN", "void",
     [("int32_t", "location", "i"), ("int32_t", "count", "i"),
      ("unsigned char", "transpose", "u"),
      ("const float*", "value", "buf:count*36")]),
    ("glUniformMatrix4fv", "BUFFER_IN", "void",
     [("int32_t", "location", "i"), ("int32_t", "count", "i"),
      ("unsigned char", "transpose", "u"),
      ("const float*", "value", "buf:count*64")]),
    ("glVertexAttrib4fv", "BUFFER_IN", "void",
     [("uint32_t", "index", "u"), ("const float*", "v", "buf:16")]),
    # --- string masuk (2) ---
    ("glBindAttribLocation", "STRING_IN", "void",
     [("uint32_t", "program", "h:program"), ("uint32_t", "index", "u"),
      ("const char*", "name", "s")]),
    ("glShaderSource", "STRING_IN", "void",
     [("uint32_t", "shader", "h:shader"), ("int32_t", "count", "i"),
      ("const char* const*", "string", "strarr"),
      ("const int32_t*", "length", "p")]),
    # --- query: nilai kembali / out dari tabel skrip (8) ---
    ("glCheckFramebufferStatus", "QUERY", "uint32_t",
     [("uint32_t", "target", "u")]),
    ("glGetAttribLocation", "QUERY", "int32_t",
     [("uint32_t", "program", "h:program"), ("const char*", "name", "s")]),
    ("glGetError", "QUERY", "uint32_t", []),
    ("glGetIntegerv", "QUERY", "void",
     [("uint32_t", "pname", "u"), ("int32_t*", "data", "p")]),
    ("glGetProgramiv", "QUERY", "void",
     [("uint32_t", "program", "h:program"), ("uint32_t", "pname", "u"),
      ("int32_t*", "params", "p")]),
    ("glGetShaderiv", "QUERY", "void",
     [("uint32_t", "shader", "h:shader"), ("uint32_t", "pname", "u"),
      ("int32_t*", "params", "p")]),
    ("glGetString", "QUERY", "const unsigned char*",
     [("uint32_t", "name", "u")]),
    ("glGetUniformLocation", "QUERY", "int32_t",
     [("uint32_t", "program", "h:program"), ("const char*", "name", "s")]),
    # --- pointer-atau-offset (2): jangan deref membabi buta ---
    ("glDrawElements", "PTR_OFF", "void",
     [("uint32_t", "mode", "u"), ("int32_t", "count", "i"),
      ("uint32_t", "type", "u"), ("const void*", "indices", "ptroff")]),
    ("glVertexAttribPointer", "PTR_OFF", "void",
     [("uint32_t", "index", "u"), ("int32_t", "size", "i"),
      ("uint32_t", "type", "u"), ("unsigned char", "normalized", "u"),
      ("int32_t", "stride", "i"), ("const void*", "pointer", "ptroff")]),
    # --- buffer keluar: perekam mengisi pola/skrip (3) ---
    ("glGetProgramInfoLog", "BUFFER_OUT", "void",
     [("uint32_t", "program", "h:program"), ("int32_t", "bufSize", "i"),
      ("int32_t*", "length", "p"), ("char*", "infoLog", "p")]),
    ("glGetShaderInfoLog", "BUFFER_OUT", "void",
     [("uint32_t", "shader", "h:shader"), ("int32_t", "bufSize", "i"),
      ("int32_t*", "length", "p"), ("char*", "infoLog", "p")]),
    ("glReadPixels", "BUFFER_OUT", "void",
     [("int32_t", "x", "i"), ("int32_t", "y", "i"),
      ("int32_t", "width", "i"), ("int32_t", "height", "i"),
      ("uint32_t", "format", "u"), ("uint32_t", "type", "u"),
      ("void*", "pixels", "p")]),
]

# Hanya lewat eglGetProcAddress; TIDAK ada slot GOT. Perekam
# eglGetProcAddress mengembalikan perekam ini (atau nullptr pada
# skenario gagal), nama tak dikenal -> nullptr + flag.
DYNAMIC = [
    ("glAlphaFuncQCOM", "SKALAR", "void",
     [("uint32_t", "func", "u"), ("float", "ref", "f")]),
    ("eglGetSystemTimeNV", "QUERY", "uint64_t", []),
    ("eglGetSystemTimeFrequencyNV", "QUERY", "uint64_t", []),
]

NOTES = {
    "eglGetDisplay": "return token display palsu tetap",
    "eglGetProcAddress": "string masuk; return perekam dinamis/nullptr skrip",
    "eglQueryString": "query string skrip per name",
    "glBindAttribLocation": "handle+string",
    "glBufferData": "data boleh nullptr (alokasi saja) — token beda dari hash kosong",
    "glCheckFramebufferStatus": "skrip: COMPLETE / INCOMPLETE_*",
    "glCreateProgram": "return handle; 0 pada skenario gagal",
    "glCreateShader": "return handle; 0 pada skenario gagal",
    "glDeleteProgram": "lifecycle: tandai mati, pakai-lagi = flag",
    "glDeleteShader": "lifecycle: tandai mati, pakai-lagi = flag",
    "glDrawElements": "indices CPU di-hash + hash tertunda vertex-attrib CPU per indeks; indices offset/buffer: attrib CPU tak ter-hash -> flag (batch25)",
    "glDrawArrays": "hash tertunda vertex-attrib CPU rentang first..first+count (batch25)",
    "glGetAttribLocation": "string masuk; lokasi sekuensial per program / -1 skrip",
    "glGetError": "antrean skrip, default NO_ERROR",
    "glGetIntegerv": "out 1..4 int tergantung pname (VIEWPORT=4)",
    "glGetProgramInfoLog": "isi string skrip + length out",
    "glGetProgramiv": "pname: LINK_STATUS/INFO_LOG_LENGTH/...",
    "glGetShaderInfoLog": "isi string skrip + length out",
    "glGetShaderiv": "pname: COMPILE_STATUS/INFO_LOG_LENGTH/...",
    "glGetString": "EXTENSIONS menggerakkan cabang — varian skenario wajib",
    "glGetUniformLocation": "string masuk; lokasi sekuensial per program / -1 skrip",
    "glReadPixels": "isi pola byte deterministik; ukuran dari w*h*bpp",
    "glShaderSource": "array string + length opsional; hash isi gabungan",
    "glTexImage2D": "pixels boleh nullptr; ukuran w*h*bpp(format,type), UNPACK_ALIGNMENT=1 diasumsikan",
    "glVertexAttribPointer": "offset bila ARRAY_BUFFER terikat / nilai kecil; pointer CPU = cpu-deferred, isi di-hash saat draw berikutnya (batch25)",
    "glAlphaFuncQCOM": "dinamis via eglGetProcAddress, tanpa slot GOT",
    "eglGetSystemTimeNV": "dinamis; jam skrip, ikat ke perekam waktu §3",
    "eglGetSystemTimeFrequencyNV": "dinamis; konstanta skrip",
}


def check(path, label):
    names = set()
    for line in open(path):
        for tok in line.split():
            if tok.startswith(("gl", "egl")) and len(tok) > 2 \
                    and tok[2:3].isupper() or tok.startswith("egl"):
                names.add(tok.split("@")[0])
    want = {n for n, *_ in E}
    got = {n for n in names if n in want or n.startswith(("gl", "egl"))}
    got = {n for n in got if n[2:3].isupper() or n.startswith("egl")}
    if got != want:
        print(f"{label}: BEDA  kurang={sorted(want-got)} "
              f"lebih={sorted(got-want)}", file=sys.stderr)
        return False
    print(f"{label}: OK {len(want)} entry point cocok tabel")
    return True


def md_table():
    print("| Entry point | Kategori | Return | Catatan normalisasi/skrip |")
    print("|---|---|---|---|")
    for name, cat, ret, _ in E + DYNAMIC:
        dyn = " *(dinamis)*" if (name, cat, ret, _) in DYNAMIC else ""
        print(f"| `{name}`{dyn} | {cat} | `{ret}` | "
              f"{NOTES.get(name, '—')} |")
    c = Counter(cat for _, cat, _, _ in E)
    print()
    print("Hitungan kategori (74 slot GOT): " +
          ", ".join(f"{k}={v}" for k, v in sorted(c.items())) +
          f"; total={sum(c.values())}. Dinamis +3.")


def arg_fmt(fmt, arg):
    if fmt == "u":
        return f'fmtU({arg})'
    if fmt == "i":
        return f'fmtI((int64_t){arg})'
    if fmt == "f":
        return f'fmtF({arg})'
    if fmt == "s":
        return f'fmtStr({arg})'
    if fmt == "p":
        return f'fmtPtr((const void*){arg})'
    if fmt.startswith("h:"):
        return f'fmtHandle("{fmt[2:]}", {arg})'
    raise ValueError(fmt)


CUSTOM = {}  # diisi di bawah: nama -> badan C++ (tanpa logCall awal)


def render_header():
    out = [CPP_HEAD]
    for name, cat, ret, args in E + DYNAMIC:
        sig = ", ".join(f"{t} {a}" for t, a, _ in args) or "void"
        out.append(f"// {name} [{cat}]")
        out.append(f'inline {ret} rec_{name}({sig}) {{')
        out.append('    std::lock_guard<std::mutex> lock(Mutex());')
        if name in CUSTOM:
            out.append(CUSTOM[name])
        else:
            parts = [arg_fmt(f, a) for _, a, f in args]
            joined = ' + "," + '.join(parts) if parts else '""'
            out.append(f'    logCall("{name}", {joined});')
            if ret != "void":
                out.append("    return {};" if ret.endswith("*")
                           else "    return 0;")
        out.append("}")
        out.append("")
    out.append("struct EntryPoint { const char* name; void* fn;"
               " const char* category; bool dynamic; };")
    out.append("inline const EntryPoint kEntryPoints[] = {")
    for name, cat, _, _ in E:
        out.append(f'    {{"{name}", (void*)&rec_{name}, "{cat}", false}},')
    for name, cat, _, _ in DYNAMIC:
        out.append(f'    {{"{name}", (void*)&rec_{name}, "{cat}", true}},')
    out.append("};")
    out.append(CPP_TAIL)
    return "\n".join(out) + "\n"


def emit_cpp(path):
    open(path, "w", encoding="utf-8", newline="\n").write(render_header())
    print(f"emit {path}: {len(E)} GOT + {len(DYNAMIC)} dinamis")


def check_header(path):
    try:
        cur = open(path, encoding="utf-8").read()
    except OSError as e:
        print(f"check-header {path}: TIDAK BISA DIBACA ({e})",
              file=sys.stderr)
        return False
    if cur != render_header():
        print(f"check-header {path}: STALE/BEDA dari generator; "
              f"regenerasi: gl_recorder_gen.py --emit-header {path}",
              file=sys.stderr)
        return False
    print(f"check-header {path}: OK identik hasil generator "
          f"({len(E)} GOT + {len(DYNAMIC)} dinamis)")
    return True


CPP_HEAD = r'''// GENERATED — JANGAN EDIT TANGAN.
// Sumber: device-test/tools/gl_recorder_gen.py (tabel 77 entry
// point batch18); regenerasi dari device-test/:
//   python3 tools/gl_recorder_gen.py --emit-header native/gl_recorder.h
// build_apk.sh menjalankan --check-header (fail-closed bila
// header stale/edit tangan) + --check-orig/--check-rev terhadap
// import dynsym kedua DSO; header ini juga masuk stale-check
// objek adapter. Desain+risiko:
// proposals/batch18/gl-recording-prep.md; integrasi:
// proposals/batch19/gl-recorder-integrate.md; installer +
// hash tertunda: proposals/batch25/gl-installer.md. Basis
// infra-cd.md §5.
// Header-only, TANPA DT_TEST/klaim di header ini; satu-satunya
// pemakai adapter adalah case diagnostik batch25
// (gl_installer_diag, 0 simbol/klaim). Perekam bernama
// rec_* (bukan gl*) agar header ini sendiri tidak
// mengintersep apa pun; installer GOT di native/gl_installer.h
// (pola wave26/37 + batch17 GotSet) memasang rec_* ke
// 74 slot x 2 DSO = 148, fail-closed.
// Hash tertunda vertex-attrib (batch25, risiko 4 prep):
// pointer CPU glVertexAttribPointer dicatat cpu-deferred dan
// isinya di-hash saat glDrawArrays/glDrawElements berikutnya
// (token va[...] di baris draw). Attrib CPU enabled yang
// belum ter-hash saat EndWindow, draw elements ber-indices
// offset/buffer, dan size/type/stride tak dikenal =
// kFlagNoHash (klaim gugur), bukan token diam.
// eglGetProcAddress perekam mengembalikan rec_* dinamis untuk
// 3 nama dikenal, nullptr+flag untuk sisanya — TIDAK PERNAH
// meneruskan ke EGL asli (jalur tak terekam = klaim batal).
//
// Aturan klaim (ringkas; lengkap di .md): log kedua sisi sama
// persis + flags==0 kedua sisi + >=2 skenario (sukses + satu
// gagal relevan) + efek non-GL dibandingkan. Urutan panggilan
// sama BUKAN bukti hasil render sama.
#pragma once
#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace glrec {

enum Flag : uint32_t {
    kFlagNone = 0,
    kFlagUnregHandle = 1u << 0,  // handle asing tak terdaftar seed
    kFlagDeletedUse = 1u << 1,   // pakai sesudah delete
    kFlagDoubleDelete = 1u << 2,
    kFlagUnknownProc = 1u << 3,  // eglGetProcAddress nama asing
    kFlagScriptExhaust = 1u << 4,
    kFlagNoHash = 1u << 5,       // format/type tak dikenal: isi tak di-hash
    kFlagStray = 1u << 6,        // panggilan di luar jendela sisi
    kFlagOversize = 1u << 7,     // buffer > cap hash
    kFlagMultiThread = 1u << 8,  // panggilan dari >1 thread
};

struct HandleInfo { int ordinal; bool alive; std::string seedName; };

// State satu vertex-attrib untuk hash tertunda (batch25).
// cpu=true: ptr menunjuk array CPU, isi di-hash saat draw.
// cpu=false: offset di boundBuffer (0 = tak ada buffer).
// hashedSinceSet di-reset BeginWindow + Enable + Pointer;
// EndWindow men-flag attrib CPU enabled yang belum ter-hash.
struct AttribState {
    bool set = false;
    bool enabled = false;
    bool cpu = false;
    bool normalized = false;
    bool hashedSinceSet = false;
    int32_t size = 0;
    uint32_t type = 0;
    int32_t stride = 0;
    const unsigned char* ptr = nullptr;  // cpu saja
    uint32_t boundBuffer = 0;            // !cpu saja
    uintptr_t offset = 0;                // !cpu saja
};

struct State {
    bool inWindow = false;
    std::thread::id ownerThread{};  // thread panggilan pertama
    bool ownerSet = false;
    uint32_t flags = kFlagNone;
    std::vector<std::string> log;
    // (kind,id) -> info; ordinal = urutan alokasi/seed per kind.
    std::map<std::pair<std::string, uint32_t>, HandleInfo> handles;
    std::map<std::string, int> nextOrdinal;
    std::map<std::string, uint32_t> nextId;  // mulai 0x1000 (wave42)
    // Skrip query: antrean per kunci; habis -> flag + nilai default.
    std::vector<uint32_t> errorQueue;
    std::map<uint64_t, std::vector<int32_t>> intQueue;  // fn<<32|pname
    std::map<uint32_t, std::string> stringTable;        // glGetString
    std::map<int32_t, std::string> eglStringTable;
    std::string infoLog = "";       // isi glGet*InfoLog
    bool compileOk = true, linkOk = true;
    uint32_t fbStatus = 0x8CD5;     // GL_FRAMEBUFFER_COMPLETE
    bool procNull = false;          // eglGetProcAddress -> nullptr
    bool createFail = false;        // Create* -> 0
    std::map<std::pair<uint32_t, std::string>, int32_t> locations;
    int32_t nextLocation = 0;
    std::vector<std::string> missingLocations;  // -> -1
    uint64_t timeNV = 0, freqNV = 1000000000ull;
    uint32_t boundArrayBuffer = 0, boundElementBuffer = 0;
    std::map<uint32_t, AttribState> attribs;  // per index
    static constexpr size_t kHashCap = 64u << 20;
};

inline State& S() { static State s; return s; }
// Satu mutex untuk semua rec_* (di luar State agar State tetap
// bisa disalin sebagai snapshot sisi). rec_* tidak memanggil
// rec_* lain dan tidak callback ke game, jadi lock per
// panggilan tidak deadlock dari dalam perekam; panggilan dari
// thread kedua tetap tercatat kFlagMultiThread (urutan log
// antar-thread tidak membuktikan apa pun -> klaim gugur).
inline std::mutex& Mutex() { static std::mutex m; return m; }

// Skenario siap pakai; klaim wajib >=2, satu di antaranya gagal
// yang relevan dengan cabang fungsi target.
enum class Scenario { kOk, kCompileFail, kLinkFail, kFbIncomplete,
                      kProcNull, kCreateFail, kErrorOnce };
inline void ApplyScenario(State& s, Scenario sc) {
    s.compileOk = sc != Scenario::kCompileFail;
    s.linkOk = sc != Scenario::kLinkFail;
    s.fbStatus = sc == Scenario::kFbIncomplete ? 0x8CD6u : 0x8CD5u;
    s.procNull = sc == Scenario::kProcNull;
    s.createFail = sc == Scenario::kCreateFail;
    if (sc == Scenario::kErrorOnce) s.errorQueue = {0x0502};  // INVALID_OPERATION
    if (!s.compileOk || !s.linkOk) s.infoLog = "scripted failure\n";
}
// API adapter: Reset per sisi/skenario, RegisterSeed sebelum
// BeginWindow, Snapshot sesudah EndWindow, lalu Compare.
inline void Reset(Scenario sc = Scenario::kOk) {
    std::lock_guard<std::mutex> lock(Mutex());
    S() = State{};
    ApplyScenario(S(), sc);
}
inline void BeginWindow() {
    std::lock_guard<std::mutex> lock(Mutex());
    S().inWindow = true;
    // Hash jendela sebelumnya tidak menutup mutasi array CPU
    // di jendela ini: tiap jendela wajib draw untuk meng-hash.
    for (auto& kv : S().attribs) kv.second.hashedSinceSet = false;
}
inline void EndWindow() {
    std::lock_guard<std::mutex> lock(Mutex());
    // Attrib CPU enabled yang tak pernah ter-hash di jendela
    // ini = isi array tak teramati (fungsi pengisi vertex
    // tanpa draw tidak boleh lolos dari perekam ini).
    for (auto& kv : S().attribs)
        if (kv.second.enabled && kv.second.set && kv.second.cpu &&
            !kv.second.hashedSinceSet)
            S().flags |= kFlagNoHash;
    S().inWindow = false;
}
inline State Snapshot() {
    std::lock_guard<std::mutex> lock(Mutex());
    return S();
}

inline uint64_t fnv(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 1099511628211ull; }
    return h;
}
inline std::string hex64(uint64_t v) {
    char b[19]; std::snprintf(b, sizeof b, "0x%016llx",
                              (unsigned long long)v); return b;
}
inline std::string fmtU(uint32_t v) {
    char b[16]; std::snprintf(b, sizeof b, "0x%x", v); return b;
}
inline std::string fmtI(int64_t v) { return std::to_string(v); }
inline std::string fmtF(float v) {  // bit-pattern: NaN/-0.0 ikut beda
    uint32_t bits; std::memcpy(&bits, &v, 4); return "f" + fmtU(bits);
}
inline std::string fmtPtr(const void* p) {
    if (!p) return "null";
    uintptr_t v = (uintptr_t)p;
    // Nilai kecil = offset GPU, bukan alamat CPU: jangan deref.
    if (v < 0x10000) return "off:" + std::to_string(v);
    return "ptr";  // alamat mentah TIDAK dibandingkan
}
inline std::string fmtStr(const char* s) {
    if (!s) return "null";
    size_t n = std::strlen(s);
    return "\"" + std::string(s, n > 64 ? 64 : n) + "\"#" +
           hex64(fnv((const unsigned char*)s, n)) + "/" +
           std::to_string(n);
}
inline std::string fmtBuf(const void* p, int64_t len) {
    if (!p) return "null/" + std::to_string(len);
    if (len < 0) { S().flags |= kFlagNoHash; return "badlen"; }
    if ((uint64_t)len > State::kHashCap) {
        S().flags |= kFlagOversize;
        return "oversize/" + std::to_string(len);
    }
    return "buf[" + std::to_string(len) + "]#" +
           hex64(fnv((const unsigned char*)p, (size_t)len));
}
// Byte-per-piksel format/type GLES2 yang dikenal; 0 = tak dikenal
// (perekam menolak menebak ukuran -> kFlagNoHash, klaim turun).
inline int bpp(uint32_t format, uint32_t type) {
    int comp = format == 0x1908 ? 4 : format == 0x1907 ? 3
             : (format == 0x1906 || format == 0x1909) ? 2
             : (format == 0x1903 || format == 0x1902 ||
                format == 0x1901) ? 1 : 0;
    int sz = type == 0x1401 || type == 0x1400 ? 1
           : type == 0x1403 || type == 0x1402 ? 2
           : type == 0x1405 || type == 0x1404 || type == 0x1406 ? 4
           : (type == 0x8033 || type == 0x8034 || type == 0x8363) ? 2
           : 0;
    if (!comp || !sz) return 0;
    if (type == 0x8033 || type == 0x8034 || type == 0x8363) return 2;
    return comp * sz;
}
inline std::string fmtHandle(const char* kind, uint32_t id) {
    if (id == 0) return std::string(kind) + "#0";
    auto it = S().handles.find({kind, id});
    if (it == S().handles.end()) {
        // Handle asing: JANGAN samakan diam-diam sebagai
        // "pertama terlihat" — itu menyembunyikan handle salah.
        // Adapter wajib RegisterSeed() sebelum jendela sisi.
        S().flags |= kFlagUnregHandle;
        return std::string(kind) + "#UNREG(" + fmtU(id) + ")";
    }
    if (!it->second.alive) S().flags |= kFlagDeletedUse;
    if (!it->second.seedName.empty())
        return std::string(kind) + "@" + it->second.seedName;
    return std::string(kind) + "#" + std::to_string(it->second.ordinal);
}
inline uint32_t allocHandle(const char* kind) {
    uint32_t& next = S().nextId[kind];
    if (!next) next = 0x1000;
    uint32_t id = next++;
    int ord = S().nextOrdinal[kind]++;
    S().handles[{kind, id}] = {ord, true, ""};
    return id;
}
inline void RegisterSeed(const char* kind, uint32_t id,
                         const char* name) {
    std::lock_guard<std::mutex> lock(Mutex());
    S().handles[{kind, id}] = {-1, true, name};
}
// Seed state attrib/buffer sebelum BeginWindow tanpa log/stray
// (adapter yang targetnya mengandalkan state terikat warisan).
// Buffer seed tetap wajib RegisterSeed agar token draw
// ternormalisasi @nama, bukan id mentah beda sisi.
inline void SeedVertexAttribCpu(uint32_t index, int32_t size,
                                uint32_t type, bool normalized,
                                int32_t stride, const void* ptr,
                                bool enabled) {
    std::lock_guard<std::mutex> lock(Mutex());
    AttribState a;
    a.set = true; a.enabled = enabled; a.cpu = true;
    a.normalized = normalized; a.size = size; a.type = type;
    a.stride = stride;
    a.ptr = static_cast<const unsigned char*>(ptr);
    S().attribs[index] = a;
}
inline void SeedVertexAttribBuffer(uint32_t index, int32_t size,
                                   uint32_t type, bool normalized,
                                   int32_t stride, uint32_t buffer,
                                   uintptr_t offset, bool enabled) {
    std::lock_guard<std::mutex> lock(Mutex());
    AttribState a;
    a.set = true; a.enabled = enabled; a.cpu = false;
    a.normalized = normalized; a.size = size; a.type = type;
    a.stride = stride; a.boundBuffer = buffer; a.offset = offset;
    S().attribs[index] = a;
}
inline void SeedBoundBuffers(uint32_t arrayBuffer,
                             uint32_t elementBuffer) {
    std::lock_guard<std::mutex> lock(Mutex());
    S().boundArrayBuffer = arrayBuffer;
    S().boundElementBuffer = elementBuffer;
}
inline std::string deleteOne(const char* kind, uint32_t id) {
    std::string s = fmtHandle(kind, id);
    if (id == 0) return s;  // delete 0 = no-op sah di GL
    auto it = S().handles.find({kind, id});
    if (it != S().handles.end()) {
        if (!it->second.alive) S().flags |= kFlagDoubleDelete;
        it->second.alive = false;
    }
    return s;
}
inline void logCall(const char* name, const std::string& args) {
    // Hanya dipanggil rec_* di bawah Mutex().
    std::thread::id tid = std::this_thread::get_id();
    if (!S().ownerSet) {
        S().ownerSet = true;
        S().ownerThread = tid;
    } else if (S().ownerThread != tid) {
        S().flags |= kFlagMultiThread;
    }
    if (!S().inWindow) S().flags |= kFlagStray;
    S().log.push_back(std::string(name) + "(" + args + ")");
}
// --- Hash tertunda vertex-attrib (batch25) -------------------
// Byte per komponen type attrib GLES2; 0 = tak dikenal
// (termasuk size di luar 1..4, mis. GL_BGRA): menolak menebak.
inline int attribTypeSize(uint32_t type) {
    return (type == 0x1400 || type == 0x1401) ? 1   // BYTE/UBYTE
         : (type == 0x1402 || type == 0x1403) ? 2   // SHORT/USHORT
         : (type == 0x1406 || type == 0x140C) ? 4   // FLOAT/FIXED
         : 0;
}
inline int64_t attribElemBytes(const AttribState& a) {
    int ts = attribTypeSize(a.type);
    if (!ts || a.size < 1 || a.size > 4) return 0;
    return (int64_t)a.size * ts;
}
// Token va[...] untuk satu draw: semua attrib enabled urut
// index. indexed=false: vertex first..first+count-1.
// indexed=true: vertex indices[0..count-1] urutan indeks
// (multiplisitas ikut). rangeKnown=false (indices offset/
// buffer, argumen draw invalid): attrib CPU = kFlagNoHash.
// Span + byte ter-hash dibatasi kHashCap SEBELUM deref;
// count==0 meng-hash kosong dan TIDAK menandai hashedSinceSet
// (isi tak dikonsumsi draw kosong).
inline std::string fmtDrawAttribs(const uint32_t* indices,
                                  int64_t first, int64_t count,
                                  bool indexed, bool rangeKnown) {
    std::string out = "va[";
    bool firstPart = true;
    for (auto& kv : S().attribs) {
        AttribState& a = kv.second;
        if (!a.enabled) continue;
        out += firstPart ? "" : ",";
        firstPart = false;
        out += std::to_string(kv.first) + ":";
        if (!a.set) {
            S().flags |= kFlagNoHash;
            out += "unset";
            continue;
        }
        if (!a.cpu) {
            out += "gpu(" + fmtHandle("buffer", a.boundBuffer) +
                   ",off:" + std::to_string((uint64_t)a.offset) + ")";
            continue;
        }
        if (!rangeKnown) {
            S().flags |= kFlagNoHash;
            out += "cpu-unhashed";
            continue;
        }
        int64_t elem = attribElemBytes(a);
        if (!elem || a.stride < 0 || !a.ptr) {
            S().flags |= kFlagNoHash;
            out += "cpu-badfmt";
            continue;
        }
        int64_t effStride = a.stride ? a.stride : elem;
        int64_t hashedBytes = count * elem;
        int64_t spanVerts = 0;
        if (count > 0) {
            if (indexed) {
                uint32_t mx = 0;
                for (int64_t i = 0; i < count; ++i)
                    if (indices[i] > mx) mx = indices[i];
                spanVerts = (int64_t)mx + 1;
            } else {
                spanVerts = first + count;
            }
        }
        // Cek overflow/cap sebelum deref: faktor dibatasi dulu.
        if (hashedBytes < 0 ||
            hashedBytes > (int64_t)State::kHashCap ||
            effStride > (int64_t)State::kHashCap ||
            (spanVerts > 0 &&
             spanVerts - 1 >
                 ((int64_t)State::kHashCap - elem) / effStride)) {
            S().flags |= kFlagOversize;
            out += "oversize";
            continue;
        }
        uint64_t h = 1469598103934665603ull;
        for (int64_t i = 0; i < count; ++i) {
            int64_t v = indexed ? (int64_t)indices[i] : first + i;
            const unsigned char* seg = a.ptr + v * effStride;
            for (int64_t b = 0; b < elem; ++b) {
                h ^= seg[b];
                h *= 1099511628211ull;
            }
        }
        if (count > 0) a.hashedSinceSet = true;
        out += "buf[" + std::to_string(hashedBytes) + "]#" + hex64(h);
    }
    return out + "]";
}
inline bool hasUnhashedCpuAttrib(const State& s) {
    for (auto& kv : s.attribs)
        if (kv.second.enabled && kv.second.set && kv.second.cpu &&
            !kv.second.hashedSinceSet)
            return true;
    return false;
}
inline int32_t scriptInt(uint32_t fnTag, uint32_t pname, int32_t def) {
    auto& q = S().intQueue[((uint64_t)fnTag << 32) | pname];
    if (q.empty()) return def;
    int32_t v = q.front(); q.erase(q.begin());
    return v;
}
inline int32_t location(uint32_t program, const char* name) {
    std::string n = name ? name : "";
    for (auto& m : S().missingLocations) if (m == n) return -1;
    auto key = std::make_pair(program, n);
    auto it = S().locations.find(key);
    if (it != S().locations.end()) return it->second;
    int32_t loc = S().nextLocation++;
    S().locations[key] = loc;
    return loc;
}
inline void rec_glAlphaFuncQCOM(uint32_t, float);
inline uint64_t rec_eglGetSystemTimeNV(void);
inline uint64_t rec_eglGetSystemTimeFrequencyNV(void);
inline void writeInfoLog(int32_t bufSize, int32_t* length, char* buf) {
    const std::string& src = S().infoLog;
    int32_t n = 0;
    if (buf && bufSize > 0) {
        n = (int32_t)std::min(src.size(), (size_t)bufSize - 1);
        std::memcpy(buf, src.data(), n); buf[n] = 0;
    }
    if (length) *length = n;
}
'''

CPP_TAIL = r'''
inline constexpr std::size_t kEntryPointCount =
    sizeof(kEntryPoints) / sizeof(kEntryPoints[0]);
inline constexpr std::size_t kGotEntryPointCount = 74;
inline constexpr std::size_t kDynamicEntryPointCount = 3;
static_assert(kEntryPointCount ==
                  kGotEntryPointCount + kDynamicEntryPointCount,
              "tabel berubah: perbarui hitungan + dokumen batch19");

// Installer: native/gl_installer.h (batch25, pola GotPatch
// wave26/37 + batch17 GotSet, tabel kEntryPoints di atas).
// Fail-closed: preflight 74 slot x 2 DSO = 148 sebelum patch
// apa pun; satu slot absen/duplikat/ekstra gl*|egl* = gagal
// total tanpa patch, mprotect gagal di tengah = patch parsial
// dipulihkan. Slot dinamis tidak punya GOT; dicapai hanya
// lewat rec_eglGetProcAddress. BELUM TERBUKTI di perangkat:
// sebelum case diagnostik gl_installer_diag lulus di perangkat
// nyata, tidak ada case yang boleh mengklaim dari perekam ini.
//
// Banding: log sama persis, flags==0 kedua sisi, jumlah per
// fungsi otomatis ikut dari log. Beda pertama dilaporkan.
inline bool Compare(const State& a, const State& b, std::string* why) {
    // Snapshot tanpa EndWindow pun tidak boleh menyembunyikan
    // attrib CPU enabled yang belum ter-hash.
    if (hasUnhashedCpuAttrib(a) || hasUnhashedCpuAttrib(b)) {
        *why = "vertex-attrib CPU enabled belum ter-hash";
        return false;
    }
    if (a.flags || b.flags) {
        *why = "flags orig=" + fmtU(a.flags) + " rev=" + fmtU(b.flags);
        return false;
    }
    if (a.log.size() != b.log.size()) {
        *why = "jumlah panggilan " + std::to_string(a.log.size()) +
               " vs " + std::to_string(b.log.size());
        return false;
    }
    for (size_t i = 0; i < a.log.size(); ++i)
        if (a.log[i] != b.log[i]) {
            *why = "beda di #" + std::to_string(i) + ": " + a.log[i] +
                   " vs " + b.log[i];
            return false;
        }
    return true;
}
}  // namespace glrec
'''

# Badan khusus: query/handle-out/buffer-out/pointer-offset/EGL.
CUSTOM.update({
    "eglGetDisplay": """
    logCall("eglGetDisplay", fmtI(display_id));
    return (void*)(uintptr_t)0xE61;  // token tetap, bukan display asli""",
    "eglGetProcAddress": """
    logCall("eglGetProcAddress", fmtStr(procname));
    if (S().procNull || !procname) return nullptr;
    std::string n = procname;
    if (n == "glAlphaFuncQCOM") return (void*)&rec_glAlphaFuncQCOM;
    if (n == "eglGetSystemTimeNV") return (void*)&rec_eglGetSystemTimeNV;
    if (n == "eglGetSystemTimeFrequencyNV")
        return (void*)&rec_eglGetSystemTimeFrequencyNV;
    S().flags |= kFlagUnknownProc;  // jangan teruskan ke EGL asli
    return nullptr;""",
    "eglQueryString": """
    logCall("eglQueryString", fmtPtr(dpy) + "," + fmtI(name));
    auto it = S().eglStringTable.find(name);
    return it == S().eglStringTable.end() ? "" : it->second.c_str();""",
    "glCreateProgram": """
    uint32_t id = S().createFail ? 0 : allocHandle("program");
    logCall("glCreateProgram", "->" + fmtHandle("program", id));
    return id;""",
    "glCreateShader": """
    uint32_t id = S().createFail ? 0 : allocHandle("shader");
    logCall("glCreateShader", fmtU(type) + "->" + fmtHandle("shader", id));
    return id;""",
    "glCheckFramebufferStatus": """
    logCall("glCheckFramebufferStatus", fmtU(target) + "->" + fmtU(S().fbStatus));
    return S().fbStatus;""",
    "glGetError": """
    uint32_t e = 0;
    if (!S().errorQueue.empty()) {
        e = S().errorQueue.front();
        S().errorQueue.erase(S().errorQueue.begin());
    }
    logCall("glGetError", "->" + fmtU(e));
    return e;""",
    "glGetIntegerv": """
    // Jumlah int per pname: VIEWPORT/SCISSOR_BOX=4,
    // MAX_VIEWPORT_DIMS/ALIASED_*_RANGE=2, sisanya 1.
    int cnt = (pname == 0x0BA2 || pname == 0x0C10) ? 4
            : (pname == 0x0D3A || pname == 0x846D || pname == 0x846E) ? 2 : 1;
    std::string vals;
    for (int i = 0; i < cnt; ++i) {
        int32_t v = scriptInt(1, pname, 0);
        if (data) data[i] = v;
        vals += (i ? "," : "") + fmtI(v);
    }
    logCall("glGetIntegerv", fmtU(pname) + "->[" + vals + "]");""",
    "glGetProgramiv": """
    int32_t def = pname == 0x8B82 ? (S().linkOk ? 1 : 0)          // LINK_STATUS
                : pname == 0x8B84 ? (int32_t)S().infoLog.size() + 1
                : pname == 0x8B83 ? 1 : 0;  // VALIDATE_STATUS
    int32_t v = scriptInt(2, pname, def);
    if (params) *params = v;
    logCall("glGetProgramiv", fmtHandle("program", program) + "," +
            fmtU(pname) + "->" + fmtI(v));""",
    "glGetShaderiv": """
    int32_t def = pname == 0x8B81 ? (S().compileOk ? 1 : 0)       // COMPILE_STATUS
                : pname == 0x8B84 ? (int32_t)S().infoLog.size() + 1
                : pname == 0x8B4F ? 1 : 0;  // SHADER_TYPE kasar; skrip bila dibaca
    int32_t v = scriptInt(3, pname, def);
    if (params) *params = v;
    logCall("glGetShaderiv", fmtHandle("shader", shader) + "," +
            fmtU(pname) + "->" + fmtI(v));""",
    "glGetProgramInfoLog": """
    writeInfoLog(bufSize, length, infoLog);
    logCall("glGetProgramInfoLog", fmtHandle("program", program) + "," +
            fmtI(bufSize) + "->" + fmtStr(infoLog));""",
    "glGetShaderInfoLog": """
    writeInfoLog(bufSize, length, infoLog);
    logCall("glGetShaderInfoLog", fmtHandle("shader", shader) + "," +
            fmtI(bufSize) + "->" + fmtStr(infoLog));""",
    "glGetString": """
    auto it = S().stringTable.find(name);
    const char* s = it == S().stringTable.end() ? "" : it->second.c_str();
    logCall("glGetString", fmtU(name) + "->" + fmtStr(s));
    return (const unsigned char*)s;""",
    "glGetAttribLocation": """
    int32_t loc = location(program, name);
    logCall("glGetAttribLocation", fmtHandle("program", program) + "," +
            fmtStr(name) + "->" + fmtI(loc));
    return loc;""",
    "glGetUniformLocation": """
    int32_t loc = location(program, name);
    logCall("glGetUniformLocation", fmtHandle("program", program) + "," +
            fmtStr(name) + "->" + fmtI(loc));
    return loc;""",
    "glShaderSource": """
    std::string all;
    for (int32_t i = 0; i < count; ++i) {
        const char* s = string ? string[i] : nullptr;
        int64_t len = !s ? 0 : (length && length[i] >= 0
                                 ? length[i] : (int64_t)std::strlen(s));
        all += fmtBuf(s, len) + ";";
    }
    logCall("glShaderSource", fmtHandle("shader", shader) + "," +
            fmtI(count) + "," + all);""",
    "glTexImage2D": """
    int b = bpp(format, type);
    std::string px = !pixels ? "null"
        : b == 0 ? (S().flags |= kFlagNoHash, std::string("nohash"))
        : fmtBuf(pixels, (int64_t)width * height * b);
    logCall("glTexImage2D", fmtU(target) + "," + fmtI(level) + "," +
            fmtI(internalformat) + "," + fmtI(width) + "x" + fmtI(height) +
            "," + fmtI(border) + "," + fmtU(format) + "," + fmtU(type) +
            "," + px);""",
    "glDrawArrays": """
    bool okRange = first >= 0 && count >= 0;
    if (!okRange) S().flags |= kFlagNoHash;
    std::string va = fmtDrawAttribs(nullptr, first, count,
                                    false, okRange);
    logCall("glDrawArrays", fmtU(mode) + "," + fmtI(first) + "," +
            fmtI(count) + "|" + va);""",
    "glEnableVertexAttribArray": """
    AttribState& a = S().attribs[index];
    if (!a.enabled) a.hashedSinceSet = false;
    a.enabled = true;
    logCall("glEnableVertexAttribArray", fmtU(index));""",
    "glDisableVertexAttribArray": """
    S().attribs[index].enabled = false;
    logCall("glDisableVertexAttribArray", fmtU(index));""",
    "glDrawElements": """
    // indices = offset bila ELEMENT_ARRAY_BUFFER terikat/nilai
    // kecil: rentang vertex tak diketahui -> attrib CPU
    // cpu-unhashed + flag. Pointer CPU: hash indeks + hash
    // tertunda attrib per indeks. Type indeks tak dikenal
    // (selain UBYTE/USHORT/UINT) = flag, bukan tebakan 4B.
    std::string idx;
    std::string va;
    int sz = type == 0x1401 ? 1 : type == 0x1403 ? 2
           : type == 0x1405 ? 4 : 0;
    if (count < 0 || !sz) {
        S().flags |= kFlagNoHash;
        idx = "badargs";
        va = fmtDrawAttribs(nullptr, 0, 0, true, false);
    } else if (S().boundElementBuffer ||
               (uintptr_t)indices < 0x10000) {
        idx = fmtPtr(indices);
        va = fmtDrawAttribs(nullptr, 0, count, true, false);
    } else if ((int64_t)count * sz >
               (int64_t)State::kHashCap) {
        S().flags |= kFlagOversize;
        idx = "oversize/" + std::to_string(count);
        va = fmtDrawAttribs(nullptr, 0, count, true, false);
    } else {
        idx = fmtBuf(indices, (int64_t)count * sz);
        std::vector<uint32_t> norm;
        norm.reserve((size_t)count);
        const unsigned char* raw =
            static_cast<const unsigned char*>(indices);
        for (int32_t i = 0; i < count; ++i) {
            uint32_t v = 0;
            std::memcpy(&v, raw + (size_t)i * sz, (size_t)sz);
            norm.push_back(v);
        }
        va = fmtDrawAttribs(norm.data(), 0, count, true, true);
    }
    logCall("glDrawElements", fmtU(mode) + "," + fmtI(count) + "," +
            fmtU(type) + "," + idx + "|" + va);""",
    "glVertexAttribPointer": """
    // Isi array CPU tidak di-hash di sini (panjang belum
    // diketahui): state dicatat, hash tertunda saat draw
    // berikutnya (fmtDrawAttribs). size/type/stride invalid
    // langsung flag agar tak menunggu draw yang mungkin absen.
    AttribState& a = S().attribs[index];
    bool wasEnabled = a.enabled;
    a = AttribState{};
    a.enabled = wasEnabled;
    a.set = true;
    a.size = size; a.type = type;
    a.normalized = normalized != 0; a.stride = stride;
    if (!attribElemBytes(a) || stride < 0)
        S().flags |= kFlagNoHash;
    std::string p;
    if (S().boundArrayBuffer || (uintptr_t)pointer < 0x10000) {
        a.cpu = false;
        a.boundBuffer = S().boundArrayBuffer;
        a.offset = (uintptr_t)pointer;
        p = fmtPtr(pointer);
    } else {
        a.cpu = true;
        a.ptr = static_cast<const unsigned char*>(pointer);
        p = "cpu-deferred";
    }
    logCall("glVertexAttribPointer", fmtU(index) + "," + fmtI(size) +
            "," + fmtU(type) + "," + fmtU(normalized) + "," +
            fmtI(stride) + "," + p);""",
    "glReadPixels": """
    int b = bpp(format, type);
    int64_t n = b ? (int64_t)width * height * b : 0;
    if (!b) S().flags |= kFlagNoHash;
    if (pixels && n > 0 && n <= (int64_t)State::kHashCap)
        for (int64_t i = 0; i < n; ++i)
            ((unsigned char*)pixels)[i] = (unsigned char)(i * 31 + 7);
    logCall("glReadPixels", fmtI(x) + "," + fmtI(y) + "," +
            fmtI(width) + "x" + fmtI(height) + "," + fmtU(format) +
            "," + fmtU(type) + "->pattern[" + fmtI(n) + "]");""",
    "glBindBuffer": """
    if (target == 0x8892) S().boundArrayBuffer = buffer;       // ARRAY_BUFFER
    if (target == 0x8893) S().boundElementBuffer = buffer;     // ELEMENT_ARRAY_BUFFER
    logCall("glBindBuffer", fmtU(target) + "," + fmtHandle("buffer", buffer));""",
    "glDeleteProgram": """
    logCall("glDeleteProgram", deleteOne("program", program));""",
    "glDeleteShader": """
    logCall("glDeleteShader", deleteOne("shader", shader));""",
    "eglGetSystemTimeNV": """
    uint64_t t = S().timeNV;
    logCall("eglGetSystemTimeNV", "->" + std::to_string(t));
    return t;""",
    "eglGetSystemTimeFrequencyNV": """
    logCall("eglGetSystemTimeFrequencyNV",
            "->" + std::to_string(S().freqNV));
    return S().freqNV;""",
})

# Gen*/Delete* array + BUFFER_IN generik dari fmt khusus.
for _name, _cat, _ret, _args in E:
    if _name in CUSTOM:
        continue
    for _t, _a, _f in _args:
        if _f.startswith("out:"):
            _kind = _f[4:]
            CUSTOM[_name] = f"""
    std::string ids;
    for (int32_t i = 0; i < n; ++i) {{
        uint32_t id = allocHandle("{_kind}");
        if ({_a}) {_a}[i] = id;
        ids += (i ? "," : "") + fmtHandle("{_kind}", id);
    }}
    logCall("{_name}", fmtI(n) + "->[" + ids + "]");"""
        elif _f.startswith("del:"):
            _kind = _f[4:]
            CUSTOM[_name] = f"""
    std::string ids;
    for (int32_t i = 0; i < n; ++i)
        ids += (i ? "," : "") +
               deleteOne("{_kind}", {_a} ? {_a}[i] : 0);
    logCall("{_name}", fmtI(n) + ",[" + ids + "]");"""
        elif _f.startswith("buf:"):
            _expr = _f[4:]
            _pre = [arg_fmt(f2, a2) for _, a2, f2 in _args
                    if not f2.startswith("buf:")]
            _parts = []
            for _, a2, f2 in _args:
                _parts.append(f'fmtBuf((const void*){a2}, (int64_t)({_expr}))'
                              if f2.startswith("buf:")
                              else arg_fmt(f2, a2))
            CUSTOM[_name] = (f'\n    logCall("{_name}", ' +
                             ' + "," + '.join(_parts) + ');')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check-orig")
    ap.add_argument("--check-rev")
    ap.add_argument("--emit-cpp")
    ap.add_argument("--emit-header")
    ap.add_argument("--check-header")
    ap.add_argument("--md-table", action="store_true")
    a = ap.parse_args()
    ok = True
    if a.check_orig:
        ok &= check(a.check_orig, "orig libGTASA.so")
    if a.check_rev:
        ok &= check(a.check_rev, "rev libdtrev.so")
    if a.emit_cpp:
        emit_cpp(a.emit_cpp)
    if a.emit_header:
        emit_cpp(a.emit_header)
    if a.check_header:
        ok &= check_header(a.check_header)
    if a.md_table:
        md_table()
    if not (a.check_orig or a.check_rev or a.emit_cpp or
            a.emit_header or a.check_header or a.md_table):
        c = Counter(cat for _, cat, _, _ in E)
        print(f"{len(E)} slot GOT + {len(DYNAMIC)} dinamis = "
              f"{len(E)+len(DYNAMIC)} entry point; kategori: {dict(c)}")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
