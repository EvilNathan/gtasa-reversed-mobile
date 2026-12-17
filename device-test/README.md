# device-test — differential unit tests on device

Standalone test APK (`com.evilnathan.gtasareversed.test`), not samptest.
It A/B-tests the reversed code against the original `libGTASA.so` on a
real device and writes structured results (`results.jsonl`) to the app's
external files dir, pullable via adb.

## How it works

- `libdtloader.so` — JNI + runner. Loads the original `libGTASA.so`
  (bundled into the local APK build only, never committed) and
  `libdtrev.so`, then forks one child per test case: a crash in either
  side is recorded for that case and the run continues.
- `libdtrev.so` — all reversed code with every defined symbol prefixed
  `rev_` (objcopy `--redefine-syms`), plus the test adapters. The prefix
  guarantees reversed code can never interpose the original's internal
  calls, so "original" really is the original.
- Adapters (`native/tests/*.cpp`) resolve both sides by mangled name
  (`dt::Ctx::pair`), call them with identical edge + random inputs at the
  ABI level, and compare outputs/side effects bitwise.
- A generated structural case checks every ledger function: present as a
  symbol in the original and as `rev_<mangled>` in the reversed build.
  That is coverage evidence, **not** behaviour evidence.

## Evidence levels

| Level | Meaning | Ledger effect |
|---|---|---|
| A/B direct | adapter calls original + reversed, outputs compared | may raise to `verified` |
| Structural | symbol exists on both sides | stays `reversed` |
| Untested | needs game/render/audio state not reproducible isolated | stays `reversed`, reason recorded |

## Build & run

```sh
GTASA_LIB_DIR=/path/to/jniLibs/arm64-v8a ./build_apk.sh   # needs libGTASA.so + libSCAnd.so + libOpenAL64.so there
adb install -r build/gtarev-test.apk
adb shell am start -n com.evilnathan.gtasareversed.test/.MainActivity [--es filter <group|case>]
adb pull /sdcard/Android/data/com.evilnathan.gtasareversed.test/files/results.jsonl
```

Game cache data (`/sdcard/GTASA`) is read-only for tests: copy any needed
subset into the app's external files dir first; never modify the cache.
