#!/usr/bin/env bash
# Build the standalone differential-test APK (no Gradle).
# Usage: GTASA_LIB_DIR=/path/to/jniLibs/arm64-v8a ./build_apk.sh
# The original libGTASA.so (+ its deps) is copied into the LOCAL build
# output only; nothing game-related is committed (see .gitignore).
set -euo pipefail
cd "$(dirname "$0")"
ROOT="$(cd .. && pwd)"
BUILD="$PWD/build"
mkdir -p "$BUILD/lib/arm64-v8a" "$BUILD/classes" "$BUILD/dex"

NDK="${NDK:-$HOME/Android/Sdk/ndk/26.2.11394342}"
TC="${TC:-$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin}"
export DT_TC="${DT_TC:-$TC}"
CXX="$TC/aarch64-linux-android26-clang++"
BT="${BUILD_TOOLS:-$HOME/Android/Sdk/build-tools/35.0.0}"
PLATFORM="${PLATFORM:-$HOME/Android/Sdk/platforms/android-35/android.jar}"
export JAVA_HOME="${JAVA_HOME:-$HOME/toolchain/jdk17}"
export TMPDIR="${TMPDIR:-$HOME/tmp-big}"
mkdir -p "$TMPDIR"

# Perekam GL (batch19): header wajib identik hasil generator;
# stale/edit tangan = build berhenti sebelum kerja mahal.
# Pemakai adapter: case diagnostik batch25 gl_installer_diag
# (0 klaim) lewat native/gl_installer.h.
python3 tools/gl_recorder_gen.py --check-header native/gl_recorder.h

GTASA_LIB_DIR="${GTASA_LIB_DIR:-$HOME/workspace/samptest/app/src/main/jniLibs/arm64-v8a}"
for lib in libGTASA.so libSCAnd.so libOpenAL64.so; do
    [ -f "$GTASA_LIB_DIR/$lib" ] || { echo "missing $GTASA_LIB_DIR/$lib"; exit 1; }
    cp -f "$GTASA_LIB_DIR/$lib" "$BUILD/lib/arm64-v8a/$lib"
done
echo "libGTASA.so sha256: $(sha256sum "$BUILD/lib/arm64-v8a/libGTASA.so" | cut -d' ' -f1)"
# Tabel perekam wajib menutup semua import gl*/egl* orig (74 slot
# GOT batch18); import GL baru tanpa klasifikasi = build gagal.
"$TC/llvm-nm" -D -u "$BUILD/lib/arm64-v8a/libGTASA.so" \
    > "$BUILD/gl-undef-orig.txt"
python3 tools/gl_recorder_gen.py --check-orig "$BUILD/gl-undef-orig.txt"

# 1. reversed code as static lib (arm64)
GEN_ARGS=()
[ -n "${CMAKE_GENERATOR:-}" ] && GEN_ARGS=(-G "$CMAKE_GENERATOR")
cmake -S "$ROOT" -B "$ROOT/build-android" "${GEN_ARGS[@]}" \
    -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 \
    -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build "$ROOT/build-android" --target gtarev -j"$(nproc)" >/dev/null
echo "gtarev static lib built"

# 2. prefix every defined symbol rev_ so reversed code can never
#    interpose the original's internal calls
"$TC/llvm-nm" --defined-only "$ROOT/build-android/libgtarev.a" \
    | awk 'NF==3 && $2 ~ /^[TtDdBbRrWwVv]$/ && $3 !~ /@/ {print $3}' | sort -u > "$BUILD/defined.txt"
awk '{print $1" rev_"$1}' "$BUILD/defined.txt" > "$BUILD/redefine.txt"
cp -f "$ROOT/build-android/libgtarev.a" "$BUILD/libgtarev_prefixed.a"
"$TC/llvm-nm" --defined-only "$ROOT/build-android/libgtarev.a" \
    | awk 'NF==3 && $3 ~ /@/ {print "--strip-symbol="$3}' > "$BUILD/strip.txt"
"$TC/llvm-objcopy" --redefine-syms="$BUILD/redefine.txt" \
    $(cat "$BUILD/strip.txt") "$BUILD/libgtarev_prefixed.a"
# Globalize local rev_* symbols (static/hidden in original too) so the
# structural case can dlsym them. Only names with exactly ONE defined
# occurrence in the whole archive (any binding): a local copy next to a
# global asm-label copy of the same _ZL name (e.g. BMPImageSetSpan in
# RtBmp.cpp.o t + MiscFree2.cpp.o T) must stay local, otherwise the
# link has two global rev_ definitions and --allow-multiple-definition
# silently picks one by archive order. With this rule rev_<name>
# deterministically resolves to the single global copy, and a pure
# TU-static (single local def) becomes the unique global.
"$TC/llvm-nm" --defined-only "$ROOT/build-android/libgtarev.a" \
    | awk 'NF==3 {count[$3]++; if ($2 ~ /^[tdb]$/) local[$3]=1}
           END {for (n in local) if (count[n]==1) print "rev_"n}' \
    | sort > "$BUILD/globalize.txt"
"$TC/llvm-objcopy" --globalize-symbols="$BUILD/globalize.txt" \
    "$BUILD/libgtarev_prefixed.a"
echo "globalized $(wc -l < "$BUILD/globalize.txt") local symbols"
echo "prefixed $(wc -l < "$BUILD/redefine.txt") defined symbols"

# 3. generated includes (cases + ledger)
python3 tools/gen_includes.py

# 4. libdtrev.so: adapters + prefixed reversed code
cat > "$BUILD/exports.map" <<'EOF'
{ global: rev_*; dtcase_*; dt_noop; local: *; };
EOF
# Link-time stub libGTASA.so (SONAME + every dynsym as a bare ret) so
# libdtrev.so gets DT_NEEDED libGTASA.so; at runtime the real library
# in the APK satisfies it. (Linking the real one fails: corrupt version
# definitions; RTLD_GLOBAL alone does not expose symbols on Android.)
mkdir -p "$BUILD/stublib"
"$TC/llvm-nm" -D --defined-only "$BUILD/lib/arm64-v8a/libGTASA.so" \
    | awk '{print $NF}' | sort -u \
    | awk '{print "    .globl "$1"\n"$1":\n    ret"}' > "$BUILD/stublib/stub.S"
"$CXX" -shared -nostdlib -Wl,-soname,libGTASA.so \
    -o "$BUILD/stublib/libGTASA.so" "$BUILD/stublib/stub.S"

DTREV_LINK=(-O2 -std=c++17 -fPIC -shared
    -Wl,--whole-archive "$BUILD/libgtarev_prefixed.a" -Wl,--no-whole-archive
    -Wl,--version-script="$BUILD/exports.map"
    -Wl,--allow-shlib-undefined -Wl,--allow-multiple-definition
    -Wl,--no-as-needed -L"$BUILD/stublib" -lGTASA
    -llog -ldl -lm)
# Compile adapters once, in parallel, to cached .o (the old form
# recompiled all ~236 test files serially in EACH of the two links
# below -- ~1h on this VM). An .o is stale when its source or any
# shared native header/generated include is newer.
mkdir -p "$BUILD/obj"
DTREV_OBJS=()
for src in native/tests/*.cpp native/noop.cpp; do
    obj="$BUILD/obj/$(basename "$src" .cpp).o"
    DTREV_OBJS+=("$obj")
    if [ ! -f "$obj" ] || [ "$src" -nt "$obj" ] \
       || [ native/framework.h -nt "$obj" ] \
       || [ native/time_rand.h -nt "$obj" ] \
       || [ native/gl_recorder.h -nt "$obj" ] \
       || [ native/gl_installer.h -nt "$obj" ] \
       || [ native/fake_jnienv.h -nt "$obj" ] \
       || [ native/fake_jni_adapter.h -nt "$obj" ] \
       || [ native/fake_jnienv_static_fields.inc -nt "$obj" ] \
       || [ native/cases.inc -nt "$obj" ] \
       || [ native/ledger.inc -nt "$obj" ]; then
        echo "$src $obj"
    fi
done > "$BUILD/obj/stale.txt"
echo "adapter objects: ${#DTREV_OBJS[@]} total, $(wc -l < "$BUILD/obj/stale.txt") to compile"
xargs -r -P"$(nproc)" -L1 sh -c \
    '"$0" -O2 -std=c++17 -fPIC -c "$1" -o "$2"' "$CXX" \
    < "$BUILD/obj/stale.txt"
"$CXX" "${DTREV_LINK[@]}" -o "$BUILD/lib/arm64-v8a/libdtrev.so" "${DTREV_OBJS[@]}"
# stub symbols nothing provides (not exported by original/deps/system)
python3 tools/gen_stubs.py "$BUILD/lib/arm64-v8a/libdtrev.so" \
    "$BUILD/lib/arm64-v8a/libGTASA.so" "$BUILD/stubs.S" \
    "$BUILD/lib/arm64-v8a/libGTASA.so" "$BUILD/lib/arm64-v8a/libSCAnd.so" \
    "$BUILD/lib/arm64-v8a/libOpenAL64.so" \
    "$TC/../sysroot/usr/lib/aarch64-linux-android/libc++_shared.so"
python3 tools/gen_aliases.py "$BUILD/defined.txt" "$ROOT/ledger/functions-arm64.csv" \
    "$BUILD/aliases.S" "$ROOT/build-android/libgtarev.a"
"$CXX" "${DTREV_LINK[@]}" -o "$BUILD/lib/arm64-v8a/libdtrev.so" \
    "${DTREV_OBJS[@]}" "$BUILD/stubs.S" "$BUILD/aliases.S"
python3 tools/neuter_init.py "$BUILD/lib/arm64-v8a/libdtrev.so"
echo "libdtrev.so: $(du -h "$BUILD/lib/arm64-v8a/libdtrev.so" | cut -f1)"
# Sisi rev juga wajib tertutup tabel perekam yang sama.
"$TC/llvm-nm" -D -u "$BUILD/lib/arm64-v8a/libdtrev.so" \
    > "$BUILD/gl-undef-rev.txt"
python3 tools/gl_recorder_gen.py --check-rev "$BUILD/gl-undef-rev.txt"

# 5. libdtloader.so: JNI + fork-per-case runner
"$CXX" -O2 -std=c++17 -fPIC -shared -o "$BUILD/lib/arm64-v8a/libdtloader.so" \
    native/loader.cpp -llog -ldl

cp -f "$TC/../sysroot/usr/lib/aarch64-linux-android/libc++_shared.so" \
    "$BUILD/lib/arm64-v8a/libc++_shared.so"

# 6. Java -> dex
# Windows build-tools only ship d8.bat/apksigner.bat: fall back to PATH shim.
D8="$BT/d8"; [ -x "$D8" ] || D8=d8
APKSIGNER="$BT/apksigner"; [ -x "$APKSIGNER" ] || APKSIGNER=apksigner
find src -name '*.java' > "$BUILD/sources.txt"
"$JAVA_HOME/bin/javac" -source 17 -target 17 -cp "$PLATFORM" \
    -d "$BUILD/classes" @"$BUILD/sources.txt"
"$D8" --lib "$PLATFORM" --output "$BUILD/dex" \
    $(find "$BUILD/classes" -name '*.class')

# 7. package + sign (debug keystore, local only)
"$BT/aapt2" link -o "$BUILD/unsigned.apk" -I "$PLATFORM" \
    --manifest AndroidManifest.xml --min-sdk-version 26 --target-sdk-version 35
cp -f "$BUILD/dex/classes.dex" "$BUILD/classes.dex"
(cd "$BUILD" && zip -q -r unsigned.apk classes.dex lib)
"$BT/zipalign" -f -p 4 "$BUILD/unsigned.apk" "$BUILD/aligned.apk"
KEYSTORE="${KEYSTORE:-$HOME/.android/debug.keystore}"
"$APKSIGNER" sign --ks "$KEYSTORE" --ks-pass pass:android \
    --key-pass pass:android --out "$BUILD/gtarev-test.apk" "$BUILD/aligned.apk"
"$APKSIGNER" verify --print-certs "$BUILD/gtarev-test.apk" | head -3
echo "APK: $BUILD/gtarev-test.apk ($(du -h "$BUILD/gtarev-test.apk" | cut -f1))"
