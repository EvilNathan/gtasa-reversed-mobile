#!/usr/bin/env python3
"""Batch25 S3: ASan/UBSan run penuh 1.313 test (konfigurasi batch22 §5).

Build dari snapshot HEAD (git archive) di ~/tmp-big, BUKAN tree kerja.
4 worker paralel; tiap worker compile TU test langsung lalu link persis
perintah CMakeFiles/<target>.dir/link.txt (flag per-target utuh:
--allow-multiple-definition, --unresolved-symbols, dll), run, hapus
exe+objek test (link-run-hapus). Bypass make: make multi-target CMake
menserialkan dan make per-target membakar CPU memindai Makefile raksasa
(teramati batch25: ~1 test/2 dtk serial, load rendah).
Resume: hasil di <logdir>/results.tsv; yang tercatat dilewati.
Log penuh hanya untuk kegagalan (fail-<nama>.log / linkfail-<nama>.log).

Pemakaian:
  git archive HEAD | tar -x -C ~/tmp-big/gtarev-asan-b25-src
  cmake -S ~/tmp-big/gtarev-asan-b25-src -B ~/tmp-big/gtarev-asan-b25-build \
    -DCMAKE_CXX_FLAGS="-O1 -g -fsanitize=address,undefined \
      -fno-sanitize=vptr -fno-sanitize-recover=all -fno-omit-frame-pointer" \
    -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined -fuse-ld=lld"
  make -C ~/tmp-big/gtarev-asan-b25-build -j4 gtarev gtarev_test_stubs
  python3 run_asan_full.py
"""
import os, re, shlex, subprocess, threading, time
from concurrent.futures import ThreadPoolExecutor

SRC = os.path.expanduser("~/tmp-big/gtarev-asan-b25-src")
BUILD = os.path.expanduser("~/tmp-big/gtarev-asan-b25-build")
LOGDIR = os.path.expanduser("~/tmp-big/asan-logs-b25")
TMPDIR = os.path.expanduser("~/tmp-big/asan-tmp-b25")
ENV = dict(os.environ, TMPDIR=TMPDIR,
           ASAN_OPTIONS="detect_leaks=0:detect_odr_violation=0",
           UBSAN_OPTIONS="print_stacktrace=1")
CXXFLAGS = ["-I" + os.path.join(SRC, "source"), "-O1", "-g",
            "-fsanitize=address,undefined", "-fno-sanitize=vptr",
            "-fno-sanitize-recover=all", "-fno-omit-frame-pointer",
            "-std=gnu++17", "-Wno-invalid-offsetof"]

os.makedirs(LOGDIR, exist_ok=True)
os.makedirs(TMPDIR, exist_ok=True)
cmake = open(os.path.join(SRC, "CMakeLists.txt")).read()
tests = re.findall(r"add_test\(NAME (\S+) COMMAND (\S+)\)", cmake)
assert len(tests) == 1313, len(tests)

results_path = os.path.join(LOGDIR, "results.tsv")
done = set()
if os.path.exists(results_path):
    for line in open(results_path):
        p = line.rstrip("\n").split("\t")
        if len(p) >= 3:
            done.add(p[0])
todo = [(n, e) for n, e in tests if n not in done]
print(f"total={len(tests)} done={len(done)} todo={len(todo)}", flush=True)

lock = threading.Lock()
out = open(results_path, "a")
counter = [len(done)]
t0 = time.time()

def work(item):
    name, exe = item
    path = os.path.join(BUILD, exe)
    link_txt = os.path.join(BUILD, "CMakeFiles", exe + ".dir", "link.txt")
    tokens = shlex.split(open(link_txt).read())
    objs = [t for t in tokens
            if t.startswith(f"CMakeFiles/{exe}.dir/") and t.endswith(".o")]
    log = ""
    ok = True
    for obj in objs:
        src_rel = obj[len(f"CMakeFiles/{exe}.dir/"):-2]
        obj_abs = os.path.join(BUILD, obj)
        if os.path.exists(obj_abs):
            continue
        os.makedirs(os.path.dirname(obj_abs), exist_ok=True)
        r = subprocess.run(["/usr/bin/c++"] + CXXFLAGS + ["-c",
                           os.path.join(SRC, src_rel), "-o", obj_abs],
                           cwd=BUILD, env=ENV, capture_output=True, text=True)
        log += r.stdout + r.stderr
        if r.returncode != 0:
            ok = False
            break
    if ok:
        r = subprocess.run(tokens, cwd=BUILD, env=ENV,
                           capture_output=True, text=True)
        log += r.stdout + r.stderr
        ok = r.returncode == 0 and os.path.exists(path)
    if not ok:
        with open(os.path.join(LOGDIR, f"linkfail-{name}.log"), "w") as lf:
            lf.write(log)
        status, rc = "LINK_FAIL", r.returncode
    else:
        try:
            r = subprocess.run([path], cwd=BUILD, env=ENV, timeout=60,
                               capture_output=True, text=True)
            rc, output = r.returncode, r.stdout + r.stderr
        except subprocess.TimeoutExpired as ex:
            rc = "TIMEOUT"
            output = (ex.stdout or b"").decode(errors="replace") + \
                     (ex.stderr or b"").decode(errors="replace")
        status = "PASS" if rc == 0 else "FAIL"
        if status == "FAIL":
            with open(os.path.join(LOGDIR, f"fail-{name}.log"), "w") as lf:
                lf.write(output)
        os.unlink(path)
    for obj in objs:
        p = os.path.join(BUILD, obj)
        if os.path.exists(p):
            os.unlink(p)
    with lock:
        out.write(f"{name}\t{status}\t{rc}\n"); out.flush()
        counter[0] += 1
        if counter[0] % 50 == 0 or counter[0] == len(tests):
            print(f"[{time.time()-t0:7.0f}s] {counter[0]}/{len(tests)}",
                  flush=True)

with ThreadPoolExecutor(max_workers=4) as ex:
    list(ex.map(work, todo))
out.close()
print("SELESAI", flush=True)
