// Fake-JNIEnv batch21, dipromosikan ke native/ batch26 (S6b).
// Desain + batas klaim: proposals/batch21/fake-jnienv.md;
// adapter + inventaris penyemaian: fake_jni_adapter.h +
// proposals/batch26/fake-jni-adapter.md. BELUM TERBUKTI di
// perangkat; 0 klaim dari header ini sendirian.
// Fallback bila attach-di-fork (batch17 D1/D2) gugur: JNIEnv/JavaVM
// karangan dengan vtable lengkap 233 slot; slot yang dipakai source
// rev (inventaris batch21) dilayani token-objek + log + script,
// slot lain = trap tercatat (flag), TIDAK PERNAH meneruskan ke ART.
//
// Layout ABI persis jni.h: JNIEnv = { const JNINativeInterface*
// functions } dengan 4 reserved + 229 entry; JavaVM = 3 reserved +
// 5 entry. Orig/rev hanya membaca functions[slot] lalu blr, jadi
// array void* cukup; adapter meng-cast FakeEnv* ke JNIEnv*.
// Tanpa #include <jni.h> agar syntax-check host mandiri; tipe di
// bawah layout-identik untuk argumen yang dilewatkan register/stack.
#pragma once
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <algorithm>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace fakejni {

// Slot JNINativeInterface (indeks = byte offset/8, TERAMATI disasm
// batch21 + jni.h NDK 26: reserved0..3 lalu urutan baku).
enum Slot : int {
    kGetVersion = 4, kFindClass = 6, kThrow = 13, kThrowNew = 14,
    kExceptionOccurred = 15, kExceptionDescribe = 16,
    kExceptionClear = 17, kFatalError = 18, kPushLocalFrame = 19,
    kPopLocalFrame = 20, kNewGlobalRef = 21, kDeleteGlobalRef = 22,
    kDeleteLocalRef = 23, kIsSameObject = 24, kNewLocalRef = 25,
    kEnsureLocalCapacity = 26, kAllocObject = 27, kNewObject = 28,
    kNewObjectV = 29, kNewObjectA = 30, kGetObjectClass = 31,
    kIsInstanceOf = 32, kGetMethodID = 33,
    kCallObject = 34, kCallBoolean = 37, kCallByte = 40,
    kCallChar = 43, kCallShort = 46, kCallInt = 49, kCallLong = 52,
    kCallFloat = 55, kCallDouble = 58, kCallVoid = 61,
    // +1 = varian V (va_list), +2 = varian A (jvalue*).
    kCallNonvirtualObject = 64, kCallNonvirtualInt = 79,
    kCallNonvirtualVoid = 91,  // AudioTrack orig (TERAMATI 0x31a604)
    kGetFieldID = 94, kGetObjectField = 95, kGetBooleanField = 96,
    kGetByteField = 97, kGetCharField = 98, kGetShortField = 99,
    kGetIntField = 100, kGetLongField = 101, kGetFloatField = 102,
    kGetDoubleField = 103, kSetObjectField = 104,
    kSetBooleanField = 105, kSetByteField = 106, kSetCharField = 107,
    kSetShortField = 108, kSetIntField = 109, kSetLongField = 110,
    kSetFloatField = 111, kSetDoubleField = 112,
    kGetStaticMethodID = 113, kCallStaticObject = 114,
    kCallStaticBoolean = 117, kCallStaticInt = 129,
    kCallStaticVoid = 138, kGetStaticFieldID = 144,
    kGetStaticObjectField = 145, kGetStaticBooleanField = 146,
    kGetStaticIntField = 150, kSetStaticObjectField = 154,
    kSetStaticIntField = 159, kNewString = 163,
    kGetStringLength = 164, kGetStringChars = 165,
    kReleaseStringChars = 166, kNewStringUTF = 167,
    kGetStringUTFLength = 168, kGetStringUTFChars = 169,
    kReleaseStringUTFChars = 170, kGetArrayLength = 171,
    kNewObjectArray = 172, kGetObjectArrayElement = 173,
    kSetObjectArrayElement = 174, kNewBooleanArray = 175,
    kNewByteArray = 176, kNewCharArray = 177, kNewShortArray = 178,
    kNewIntArray = 179, kNewLongArray = 180, kNewFloatArray = 181,
    kNewDoubleArray = 182, kGetBooleanArrayElements = 183,
    kGetByteArrayElements = 184, kGetIntArrayElements = 187,
    kGetFloatArrayElements = 189, kReleaseBooleanArrayElements = 191,
    kReleaseByteArrayElements = 192, kReleaseIntArrayElements = 195,
    kReleaseFloatArrayElements = 197, kGetBooleanArrayRegion = 199,
    kGetByteArrayRegion = 200, kGetIntArrayRegion = 203,
    kGetFloatArrayRegion = 205, kSetBooleanArrayRegion = 207,
    kSetByteArrayRegion = 208, kSetIntArrayRegion = 211,
    kSetFloatArrayRegion = 213,
    kRegisterNatives = 215, kUnregisterNatives = 216,
    kMonitorEnter = 217, kMonitorExit = 218, kGetJavaVM = 219,
    kGetStringRegion = 220, kGetStringUTFRegion = 221,
    kGetPrimitiveArrayCritical = 222,  // AudioTrack orig, bukan
    kReleasePrimitiveArrayCritical = 223,  // GetByteArrayElements
    kGetStringCritical = 224, kReleaseStringCritical = 225,
    kNewWeakGlobalRef = 226, kDeleteWeakGlobalRef = 227,
    kExceptionCheck = 228, kNewDirectByteBuffer = 229,
    kGetDirectBufferAddress = 230, kGetDirectBufferCapacity = 231,
    kGetObjectRefType = 232, kSlotCount = 233,
};
// JNIInvokeInterface: reserved0..2, DestroyJavaVM=3,
// AttachCurrentThread=4, DetachCurrentThread=5, GetEnv=6,
// AttachCurrentThreadAsDaemon=7.
constexpr int kVmSlotCount = 8;
constexpr int32_t kJniOk = 0, kJniErr = -1, kJniEDetached = -2,
                  kJniEVersion = -3;
constexpr int32_t kJniVersion16 = 0x00010006;

enum Flag : uint32_t {
    kFlagNone = 0,
    kFlagUnknownSlot = 1u << 0,   // slot tak terimplementasi dipanggil
    kFlagUnknownClass = 1u << 1,  // FindClass di luar kontrak dikenal
    kFlagLookupMiss = 1u << 2,    // miss dimodelkan (mis. BACKSPACE)
    kFlagScriptExhaust = 1u << 3, // antrean script habis -> default
    kFlagSpecError = 1u << 4,     // baris spec rusak
    kFlagDeletedUse = 1u << 5,    // pakai ref sesudah Delete*Ref
    kFlagPendingCall = 1u << 6,   // panggilan saat exception pending
    kFlagBadArg = 1u << 7,        // token asing/null tak terduga
    kFlagMultiThread = 1u << 8,   // >1 thread (info, bukan gagal)
    kFlagFatal = 1u << 9,         // FatalError dipanggil
};

struct Obj;
struct Ref { Obj* obj; int kind; bool alive; };  // kind 1 local 2 global 3 weak
struct Id {
    std::string cls, name, sig;
    bool isStatic, isField;
};
struct Value {
    enum Type { kNull, kBool, kInt, kLong, kFloat, kDouble, kObj,
                kBytes, kThrow, kMiss } type = kNull;
    int64_t i = 0; double d = 0; Ref* ref = nullptr;
    std::vector<uint8_t> bytes;
};
struct Obj {
    enum Kind { kClass, kObject, kString, kByteArray, kIntArray,
                kBoolArray, kFloatArray, kObjectArray, kThrowable }
        kind = kObject;
    std::string cls;        // nama kelas (slash) pemilik objek
    int ordinal = 0;        // urutan alokasi per Reset (deterministik)
    std::string str;        // kString
    std::vector<uint8_t> bytes;
    std::vector<int32_t> ints;
    std::vector<float> floats;
    std::vector<Ref*> elems;
    std::map<std::string, Value> fields;  // kunci name+sig
};
struct NativeReg { std::string cls, name, sig; void* fn; };

struct State {
    std::mutex mu;
    std::vector<std::string> log;
    uint32_t flags = kFlagNone;
    std::string pending;              // exception pending ("" = tidak)
    std::map<std::string, std::deque<Value>> script;
    std::vector<std::unique_ptr<Obj>> objs;
    std::vector<std::unique_ptr<Ref>> refs;
    std::vector<std::unique_ptr<Id>> ids;
    std::map<std::string, Id*> idIntern;
    std::map<std::string, Ref*> classRefs;
    std::vector<NativeReg> natives;
    std::map<void*, std::vector<uint8_t>> checkouts;  // elements/critical
    std::map<std::thread::id, int> threadOrd;
    std::map<std::thread::id, bool> attached;
    int nextOrdinal = 1;
    void* envPtr = nullptr; void* vmPtr = nullptr;
};
inline State& S() { static State s; return s; }

// ---- tabel kontrak (batch17: 15 kelas FindClass + framework) ----
inline bool KnownClass(const std::string& n) {
    static const char* kKnown[] = {
        "com/nvidia/devtech/NvEventQueueActivity",
        "com/nvidia/devtech/NvEventQueueActivity$RawData",
        "com/nvidia/devtech/NvEventQueueActivity$RawTexture",
        "com/nvidia/devtech/NvUtil",
        "com/wardrumstudios/utils/WarAdMob",
        "com/wardrumstudios/utils/WarBilling",
        "com/wardrumstudios/utils/WarGamepad",
        "com/wardrumstudios/utils/WarHttp",
        "com/wardrumstudios/utils/WarMedia",
        "com/wardrumstudios/utils/WarService",
        "android/media/AudioTrack", "android/view/KeyEvent",
        "android/view/MotionEvent", "android/view/ViewRoot",
        "java/lang/Thread", "java/lang/String", "java/lang/Object",
        "java/lang/Throwable", "java/lang/Class",
    };
    for (const char* k : kKnown) if (n == k) return true;
    return false;
}
// Nilai statis asli Android (javap -constants android-35, batch21).
// KEYCODE_BACKSPACE sengaja TIDAK ada: bukan field KeyEvent asli,
// GetStaticFieldID-nya miss + NoSuchFieldError (MapKey membersihkan).
struct StaticInt { const char* cls; const char* name; int32_t v; };
inline const StaticInt kStaticInts[] = {
#include "fake_jnienv_static_fields.inc"
};

inline std::string ShortCls(const std::string& cls) {
    size_t p = cls.rfind('/');
    return p == std::string::npos ? cls : cls.substr(p + 1);
}
inline void LogLine(std::string s) {
    State& st = S();
    char buf[16];
    std::snprintf(buf, sizeof buf, "%zu|", st.log.size());
    st.log.push_back(buf + s);
}
inline int ThreadOrd() {
    State& st = S();
    auto id = std::this_thread::get_id();
    auto it = st.threadOrd.find(id);
    if (it != st.threadOrd.end()) return it->second;
    int ord = (int)st.threadOrd.size();
    st.threadOrd[id] = ord;
    if (ord > 0) st.flags |= kFlagMultiThread;
    return ord;
}
inline Ref* NewRef(Obj* o, int kind) {
    State& st = S();
    st.refs.push_back(std::unique_ptr<Ref>(new Ref{o, kind, true}));
    return st.refs.back().get();
}
inline Obj* NewObj(Obj::Kind kind, const std::string& cls) {
    State& st = S();
    st.objs.push_back(std::unique_ptr<Obj>(new Obj()));
    Obj* o = st.objs.back().get();
    o->kind = kind; o->cls = cls; o->ordinal = st.nextOrdinal++;
    return o;
}
inline Obj* Deref(void* h, const char* what) {
    if (!h) return nullptr;
    Ref* r = static_cast<Ref*>(h);
    // Token asing tidak bisa divalidasi penuh; adapter hanya
    // menyemai token dari fake ini (lihat .md §penyemaian).
    if (!r->alive) { S().flags |= kFlagDeletedUse; LogLine(std::string("DELETED-USE|") + what); }
    return r->obj;
}
inline std::string Describe(Ref* r) {
    if (!r) return "null";
    Obj* o = r->obj;
    if (o->kind == Obj::kString) return "\"" + o->str + "\"";
    if (o->kind == Obj::kByteArray || o->kind == Obj::kIntArray ||
        o->kind == Obj::kBoolArray || o->kind == Obj::kFloatArray ||
        o->kind == Obj::kObjectArray) {
        size_t n = o->kind == Obj::kByteArray || o->kind == Obj::kBoolArray
                       ? o->bytes.size()
                       : o->kind == Obj::kIntArray ? o->ints.size()
                       : o->kind == Obj::kFloatArray ? o->floats.size()
                                                     : o->elems.size();
        char b[64];
        std::snprintf(b, sizeof b, "%s[%zu]#%d", ShortCls(o->cls).c_str(), n, o->ordinal);
        return b;
    }
    char b[128];
    std::snprintf(b, sizeof b, "%s#%d", ShortCls(o->cls).c_str(), o->ordinal);
    return b;
}
inline std::string HexBytes(const std::vector<uint8_t>& v) {
    std::string s = "bytes[" + std::to_string(v.size()) + "]:";
    char b[4];
    for (size_t i = 0; i < v.size() && i < 16; ++i) {
        std::snprintf(b, sizeof b, "%02x", v[i]); s += b;
    }
    if (v.size() > 16) s += "..";
    uint32_t h = 2166136261u;
    for (uint8_t c : v) { h ^= c; h *= 16777619u; }
    char fb[16];
    std::snprintf(fb, sizeof fb, "|fnv=%08x", h); s += fb;
    return s;
}
// Parse daftar tipe argumen "(...)R"; kembalikan tipe + posisi return.
inline std::vector<std::string> ArgTypes(const std::string& sig,
                                         std::string* ret) {
    std::vector<std::string> out;
    size_t i = 1;
    while (i < sig.size() && sig[i] != ')') {
        size_t start = i;
        while (i < sig.size() && sig[i] == '[') ++i;
        if (i < sig.size() && sig[i] == 'L') {
            while (i < sig.size() && sig[i] != ';') ++i;
            if (i < sig.size()) ++i;
        } else if (i < sig.size()) ++i;
        out.push_back(sig.substr(start, i - start));
    }
    if (ret) *ret = i + 1 < sig.size() ? sig.substr(i + 1) : "V";
    return out;
}
inline std::string FmtValue(const Value& v, const std::string& type) {
    char b[64];
    switch (v.type) {
        case Value::kBool: return v.i ? "true" : "false";
        case Value::kInt: case Value::kLong:
            std::snprintf(b, sizeof b, "%lld", (long long)v.i); return b;
        case Value::kFloat: case Value::kDouble:
            std::snprintf(b, sizeof b, "%g", v.d); return b;
        case Value::kObj: return Describe(v.ref);
        case Value::kBytes: return HexBytes(v.bytes);
        default: return type == "V" ? "void" : "null";
    }
}
// Default deterministik = cermin default stub Java batch17.
inline Value DefaultFor(const std::string& key, const std::string& ret) {
    Value v;
    auto has = [&](const char* s) { return key.find(s) != std::string::npos; };
    if (ret == "Z") {
        v.type = Value::kBool;
        v.i = (has("InitEGLAndGLES2") || has("swapBuffers") ||
               has("makeCurrent") || has("unMakeCurrent") ||
               has("getSupportPauseResume") || has("InitBilling") ||
               has("IsCloudAvailable") || has("isNetworkAvailable") ||
               has("hasAppLocalValue")) ? 1 : 0;
    } else if (ret == "I" || ret == "S" || ret == "B" || ret == "C") {
        v.type = Value::kInt;
        v.i = has("GetDeviceType") ? 1 : has("getMinBufferSize") ? 4096 : 0;
    } else if (ret == "J") { v.type = Value::kLong; v.i = 0; }
    else if (ret == "F" || ret == "D") {
        v.type = ret == "F" ? Value::kFloat : Value::kDouble;
        v.d = has("GetScreenWidthInches") ? 5.0 : 0.0;
    } else if (ret == "Ljava/lang/String;") {
        v.type = Value::kObj;
        Obj* o = NewObj(Obj::kString, "java/lang/String");
        o->str = "stub-" + key.substr(0, key.find('('));
        v.ref = NewRef(o, 1);
    } else if (ret == "[B") {
        v.type = Value::kObj;
        Obj* o = NewObj(Obj::kByteArray, "[B");
        o->bytes = {1, 2, 3, 4};
        v.ref = NewRef(o, 1);
    } else if (ret.size() > 1 && ret[0] == 'L') {
        std::string cls = ret.substr(1, ret.size() - 2);
        v.type = Value::kObj;
        Obj* o = NewObj(Obj::kObject, cls);
        if (cls.find("$RawData") != std::string::npos) {
            Value len; len.type = Value::kInt; len.i = 4;
            o->fields["lengthI"] = len;
            Obj* d = NewObj(Obj::kByteArray, "[B"); d->bytes = {1, 2, 3, 4};
            Value dv; dv.type = Value::kObj; dv.ref = NewRef(d, 1);
            o->fields["data[B"] = dv;
        } else if (cls.find("$RawTexture") != std::string::npos) {
            Value w; w.type = Value::kInt; w.i = 2; o->fields["widthI"] = w;
            Value h; h.type = Value::kInt; h.i = 2; o->fields["heightI"] = h;
            Obj* d = NewObj(Obj::kByteArray, "[B"); d->bytes = {1, 2, 3, 4};
            Value dv; dv.type = Value::kObj; dv.ref = NewRef(d, 1);
            o->fields["data[B"] = dv;
        }
        v.ref = NewRef(o, 1);
    }
    return v;
}
inline Value NextScript(const std::string& key, const std::string& ret,
                        bool* threw) {
    State& st = S();
    *threw = false;
    auto it = st.script.find(key);
    if (it != st.script.end()) {
        if (!it->second.empty()) {
            Value v = it->second.front(); it->second.pop_front();
            if (v.type == Value::kThrow) {
                *threw = true;
                st.pending = "java/lang/RuntimeException:scripted:" + key;
                return Value();
            }
            if (v.type == Value::kBytes && ret == "[B") {
                Value o; o.type = Value::kObj;
                Obj* a = NewObj(Obj::kByteArray, "[B"); a->bytes = v.bytes;
                o.ref = NewRef(a, 1); return o;
            }
            if (v.type == Value::kObj && v.ref == nullptr &&
                ret == "Ljava/lang/String;") { /* str: di bawah */ }
            return v;
        }
        st.flags |= kFlagScriptExhaust;
        LogLine("SCRIPT-EXHAUST|" + key);
    }
    return DefaultFor(key, ret);
}
inline void NotePending(const char* what) {
    State& st = S();
    if (!st.pending.empty() &&
        std::strcmp(what, "ExceptionClear") != 0 &&
        std::strcmp(what, "ExceptionCheck") != 0 &&
        std::strcmp(what, "ExceptionOccurred") != 0 &&
        std::strcmp(what, "ExceptionDescribe") != 0 &&
        std::strcmp(what, "DeleteLocalRef") != 0 &&
        std::strcmp(what, "DeleteGlobalRef") != 0 &&
        std::strcmp(what, "PushLocalFrame") != 0 &&
        std::strcmp(what, "PopLocalFrame") != 0) {
        st.flags |= kFlagPendingCall;
        LogLine(std::string("PENDING-CALL|") + what + "|" + st.pending);
    }
}

// ---- implementasi slot ----
inline Ref* ClassRef(const std::string& name) {
    State& st = S();
    auto it = st.classRefs.find(name);
    if (it != st.classRefs.end()) return it->second;
    Obj* o = NewObj(Obj::kClass, name);
    Ref* r = NewRef(o, 2);
    st.classRefs[name] = r;
    return r;
}
inline void* FnFindClass(void*, const char* name) {
    std::lock_guard<std::mutex> lk(S().mu);
    NotePending("FindClass");
    std::string n = name ? name : "(null)";
    bool known = KnownClass(n);
    if (!known) S().flags |= kFlagUnknownClass;
    LogLine("FindClass|" + n + (known ? "" : "|UNKNOWN"));
    if (!known) {  // model ART: miss + NoClassDefFoundError
        S().pending = "java/lang/NoClassDefFoundError:" + n;
        S().flags |= kFlagLookupMiss;
        return nullptr;
    }
    return ClassRef(n);
}
inline Id* InternId(const std::string& cls, const char* name,
                    const char* sig, bool isStatic, bool isField) {
    State& st = S();
    std::string key = cls + "|" + name + "|" + sig +
                      (isStatic ? "|S" : "|I") + (isField ? "|F" : "|M");
    auto it = st.idIntern.find(key);
    if (it != st.idIntern.end()) return it->second;
    st.ids.push_back(std::unique_ptr<Id>(new Id{cls, name, sig, isStatic, isField}));
    st.idIntern[key] = st.ids.back().get();
    return st.ids.back().get();
}
inline void* Lookup(void* clsH, const char* name, const char* sig,
                    bool isStatic, bool isField, const char* what) {
    std::lock_guard<std::mutex> lk(S().mu);
    NotePending(what);
    Obj* c = Deref(clsH, what);
    std::string cls = c ? c->cls : "(null-class)";
    std::string key = ShortCls(cls) + "." + (name ? name : "?") +
                      (sig ? sig : "?");
    // Miss yang dimodelkan: field statis di luar tabel asli, atau
    // script "miss:" untuk kunci ini.
    bool miss = false;
    if (isField && isStatic) {
        miss = true;
        for (const auto& e : kStaticInts)
            if (cls == e.cls && name && std::strcmp(name, e.name) == 0)
                miss = false;
    }
    auto sit = S().script.find("miss:" + key);
    if (sit != S().script.end() && !sit->second.empty()) {
        sit->second.pop_front(); miss = true;
    }
    LogLine(std::string(what) + "|" + cls + "." + (name ? name : "?") +
            (sig ? sig : "?") + (miss ? "|MISS" : ""));
    if (miss || !c) {
        S().flags |= kFlagLookupMiss;
        S().pending = std::string(isField ? "java/lang/NoSuchFieldError:"
                                          : "java/lang/NoSuchMethodError:") + key;
        return nullptr;
    }
    return InternId(cls, name, sig, isStatic, isField);
}
inline void* FnGetMethodID(void*, void* c, const char* n, const char* s) {
    return Lookup(c, n, s, false, false, "GetMethodID");
}
inline void* FnGetStaticMethodID(void*, void* c, const char* n, const char* s) {
    return Lookup(c, n, s, true, false, "GetStaticMethodID");
}
inline void* FnGetFieldID(void*, void* c, const char* n, const char* s) {
    return Lookup(c, n, s, false, true, "GetFieldID");
}
inline void* FnGetStaticFieldID(void*, void* c, const char* n, const char* s) {
    return Lookup(c, n, s, true, true, "GetStaticFieldID");
}

// Panggilan method: receiver/kelas + id + argumen terparse signature.
inline Value DoCall(const char* what, void* recvH, Id* id,
                    const std::vector<Value>& args) {
    State& st = S();
    NotePending(what);
    if (!id) {
        st.flags |= kFlagBadArg;
        LogLine(std::string(what) + "|(null-id)");
        return Value();
    }
    std::string ret;
    std::vector<std::string> types = ArgTypes(id->sig, &ret);
    std::string key = ShortCls(id->cls) + "." + id->name + id->sig;
    std::string line = std::string(what) + "|" + key + "|recv=" +
                       Describe(static_cast<Ref*>(recvH)) + "|";
    for (size_t i = 0; i < args.size(); ++i) {
        if (i) line += ",";
        line += FmtValue(args[i], i < types.size() ? types[i] : "?");
    }
    bool threw = false;
    Value v = NextScript(key, ret, &threw);
    line += "|->" + (threw ? std::string("THROW") : FmtValue(v, ret));
    LogLine(line);
    return v;
}
inline std::vector<Value> ArgsFromVa(const std::string& sig, va_list ap) {
    std::vector<Value> out;
    for (const std::string& t : ArgTypes(sig, nullptr)) {
        Value v;
        if (t == "Z" || t == "B" || t == "C" || t == "S" || t == "I") {
            v.type = t == "Z" ? Value::kBool : Value::kInt;
            v.i = va_arg(ap, int);
        } else if (t == "J") { v.type = Value::kLong; v.i = va_arg(ap, int64_t); }
        else if (t == "F") { v.type = Value::kFloat; v.d = va_arg(ap, double); }
        else if (t == "D") { v.type = Value::kDouble; v.d = va_arg(ap, double); }
        else { v.type = Value::kObj; v.ref = va_arg(ap, Ref*); }
        out.push_back(v);
    }
    return out;
}
struct JValue {  // layout jvalue (union 8 byte)
    union { uint8_t z; int8_t b; uint16_t c; int16_t s; int32_t i;
            int64_t j; float f; double d; void* l; };
};
inline std::vector<Value> ArgsFromA(const std::string& sig, const JValue* a) {
    std::vector<Value> out;
    size_t i = 0;
    for (const std::string& t : ArgTypes(sig, nullptr)) {
        Value v; const JValue& j = a[i++];
        if (t == "Z") { v.type = Value::kBool; v.i = j.z; }
        else if (t == "B") { v.type = Value::kInt; v.i = j.b; }
        else if (t == "C") { v.type = Value::kInt; v.i = j.c; }
        else if (t == "S") { v.type = Value::kInt; v.i = j.s; }
        else if (t == "I") { v.type = Value::kInt; v.i = j.i; }
        else if (t == "J") { v.type = Value::kLong; v.i = j.j; }
        else if (t == "F") { v.type = Value::kFloat; v.d = j.f; }
        else if (t == "D") { v.type = Value::kDouble; v.d = j.d; }
        else { v.type = Value::kObj; v.ref = static_cast<Ref*>(j.l); }
        out.push_back(v);
    }
    return out;
}
// Generator Call* (variadic/V/A) untuk semua tipe return yang dipakai.
#define FAKEJNI_CALL(NAME, RET, CONV)                                     \
    inline RET FnCall##NAME(void*, void* r, void* id, ...) {              \
        std::lock_guard<std::mutex> lk(S().mu);                           \
        va_list ap; va_start(ap, id);                                     \
        auto args = id ? ArgsFromVa(static_cast<Id*>(id)->sig, ap)        \
                       : std::vector<Value>();                            \
        va_end(ap);                                                       \
        Value v = DoCall("Call" #NAME "Method", r,                        \
                         static_cast<Id*>(id), args);                     \
        return CONV;                                                      \
    }                                                                     \
    inline RET FnCall##NAME##V(void*, void* r, void* id, va_list ap) {    \
        std::lock_guard<std::mutex> lk(S().mu);                           \
        auto args = id ? ArgsFromVa(static_cast<Id*>(id)->sig, ap)        \
                       : std::vector<Value>();                            \
        Value v = DoCall("Call" #NAME "MethodV", r,                       \
                         static_cast<Id*>(id), args);                     \
        return CONV;                                                      \
    }                                                                     \
    inline RET FnCall##NAME##A(void*, void* r, void* id,                  \
                               const JValue* a) {                         \
        std::lock_guard<std::mutex> lk(S().mu);                           \
        auto args = id ? ArgsFromA(static_cast<Id*>(id)->sig, a)          \
                       : std::vector<Value>();                            \
        Value v = DoCall("Call" #NAME "MethodA", r,                       \
                         static_cast<Id*>(id), args);                     \
        return CONV;                                                      \
    }
FAKEJNI_CALL(Object, void*, v.ref)
FAKEJNI_CALL(Boolean, uint8_t, (uint8_t)(v.i != 0))
FAKEJNI_CALL(Byte, int8_t, (int8_t)v.i)
FAKEJNI_CALL(Char, uint16_t, (uint16_t)v.i)
FAKEJNI_CALL(Short, int16_t, (int16_t)v.i)
FAKEJNI_CALL(Int, int32_t, (int32_t)v.i)
FAKEJNI_CALL(Long, int64_t, v.i)
FAKEJNI_CALL(Float, float, (float)v.d)
FAKEJNI_CALL(Double, double, v.d)
#undef FAKEJNI_CALL
inline void FnCallVoid(void*, void* r, void* id, ...) {
    std::lock_guard<std::mutex> lk(S().mu);
    va_list ap; va_start(ap, id);
    auto args = id ? ArgsFromVa(static_cast<Id*>(id)->sig, ap)
                   : std::vector<Value>();
    va_end(ap);
    DoCall("CallVoidMethod", r, static_cast<Id*>(id), args);
}
inline void FnCallVoidV(void*, void* r, void* id, va_list ap) {
    std::lock_guard<std::mutex> lk(S().mu);
    auto args = id ? ArgsFromVa(static_cast<Id*>(id)->sig, ap)
                   : std::vector<Value>();
    DoCall("CallVoidMethodV", r, static_cast<Id*>(id), args);
}
inline void FnCallVoidA(void*, void* r, void* id, const JValue* a) {
    std::lock_guard<std::mutex> lk(S().mu);
    auto args = id ? ArgsFromA(static_cast<Id*>(id)->sig, a)
                   : std::vector<Value>();
    DoCall("CallVoidMethodA", r, static_cast<Id*>(id), args);
}
// Static + nonvirtual: argumen ekstra kelas di depan id (nonvirtual)
// atau receiver = kelas (static). Log membedakan jalurnya.
#define FAKEJNI_CALL2(NAME, RET, CONV, ...)                             \
    inline RET Fn##NAME(void*, void* r, __VA_ARGS__ void* id, ...) {            \
        std::lock_guard<std::mutex> lk(S().mu);                           \
        va_list ap; va_start(ap, id);                                     \
        auto args = id ? ArgsFromVa(static_cast<Id*>(id)->sig, ap)        \
                       : std::vector<Value>();                            \
        va_end(ap);                                                       \
        Value v = DoCall(#NAME, r, static_cast<Id*>(id), args);           \
        return CONV;                                                      \
    }                                                                     \
    inline RET Fn##NAME##V(void*, void* r, __VA_ARGS__ void* id, va_list ap) {  \
        std::lock_guard<std::mutex> lk(S().mu);                           \
        auto args = id ? ArgsFromVa(static_cast<Id*>(id)->sig, ap)        \
                       : std::vector<Value>();                            \
        Value v = DoCall(#NAME "V", r, static_cast<Id*>(id), args);       \
        return CONV;                                                      \
    }                                                                     \
    inline RET Fn##NAME##A(void*, void* r, __VA_ARGS__ void* id,                \
                           const JValue* a) {                             \
        std::lock_guard<std::mutex> lk(S().mu);                           \
        auto args = id ? ArgsFromA(static_cast<Id*>(id)->sig, a)          \
                       : std::vector<Value>();                            \
        Value v = DoCall(#NAME "A", r, static_cast<Id*>(id), args);       \
        return CONV;                                                      \
    }
FAKEJNI_CALL2(CallStaticObject, void*, v.ref, )
FAKEJNI_CALL2(CallStaticBoolean, uint8_t, (uint8_t)(v.i != 0), )
FAKEJNI_CALL2(CallStaticInt, int32_t, (int32_t)v.i, )
FAKEJNI_CALL2(CallNonvirtualObject, void*, v.ref, void*,)
FAKEJNI_CALL2(CallNonvirtualInt, int32_t, (int32_t)v.i, void*,)
#undef FAKEJNI_CALL2
inline void FnCallStaticVoid(void*, void* r, void* id, ...) {
    std::lock_guard<std::mutex> lk(S().mu);
    va_list ap; va_start(ap, id);
    auto args = id ? ArgsFromVa(static_cast<Id*>(id)->sig, ap)
                   : std::vector<Value>();
    va_end(ap);
    DoCall("CallStaticVoidMethod", r, static_cast<Id*>(id), args);
}
inline void FnCallNonvirtualVoid(void*, void* r, void* cls, void* id, ...) {
    std::lock_guard<std::mutex> lk(S().mu);
    (void)cls;
    va_list ap; va_start(ap, id);
    auto args = id ? ArgsFromVa(static_cast<Id*>(id)->sig, ap)
                   : std::vector<Value>();
    va_end(ap);
    DoCall("CallNonvirtualVoidMethod", r, static_cast<Id*>(id), args);
}
inline void FnCallNonvirtualVoidV(void*, void* r, void*, void* id,
                                  va_list ap) {
    std::lock_guard<std::mutex> lk(S().mu);
    auto args = id ? ArgsFromVa(static_cast<Id*>(id)->sig, ap)
                   : std::vector<Value>();
    DoCall("CallNonvirtualVoidMethodV", r, static_cast<Id*>(id), args);
}
inline void FnCallNonvirtualVoidA(void*, void* r, void*, void* id,
                                  const JValue* a) {
    std::lock_guard<std::mutex> lk(S().mu);
    auto args = id ? ArgsFromA(static_cast<Id*>(id)->sig, a)
                   : std::vector<Value>();
    DoCall("CallNonvirtualVoidMethodA", r, static_cast<Id*>(id), args);
}

// ---- field ----
inline Value GetFieldVal(void* recvH, void* idH, const char* what) {
    State& st = S();
    NotePending(what);
    Id* id = static_cast<Id*>(idH);
    if (!id) { st.flags |= kFlagBadArg; LogLine(std::string(what) + "|(null-id)"); return Value(); }
    std::string key = ShortCls(id->cls) + "." + id->name + id->sig;
    Value v;
    if (id->isStatic) {
        bool found = false;
        for (const auto& e : kStaticInts)
            if (id->cls == e.cls && id->name == e.name) {
                v.type = Value::kInt; v.i = e.v; found = true;
            }
        if (!found) v = DefaultFor(key, id->sig);
    } else {
        Obj* o = Deref(recvH, what);
        auto it = o ? o->fields.find(id->name + id->sig)
                    : std::map<std::string, Value>::iterator();
        if (o && it != o->fields.end()) v = it->second;
        else {
            bool threw = false;
            v = NextScript(key, id->sig, &threw);
            if (threw) v = Value();
        }
    }
    LogLine(std::string(what) + "|" + key + "|recv=" +
            Describe(static_cast<Ref*>(recvH)) + "|->" +
            FmtValue(v, id->sig));
    return v;
}
inline void SetFieldVal(void* recvH, void* idH, Value v, const char* what) {
    NotePending(what);
    Id* id = static_cast<Id*>(idH);
    if (!id) { S().flags |= kFlagBadArg; return; }
    Obj* o = Deref(recvH, what);
    if (o && !id->isStatic) o->fields[id->name + id->sig] = v;
    LogLine(std::string(what) + "|" + ShortCls(id->cls) + "." + id->name +
            id->sig + "|recv=" + Describe(static_cast<Ref*>(recvH)) +
            "|=" + FmtValue(v, id->sig));
}
#define FAKEJNI_GETFIELD(NAME, RET, CONV)                                 \
    inline RET FnGet##NAME##Field(void*, void* r, void* id) {             \
        std::lock_guard<std::mutex> lk(S().mu);                           \
        Value v = GetFieldVal(r, id, "Get" #NAME "Field");                \
        return CONV;                                                      \
    }                                                                     \
    inline RET FnGetStatic##NAME##Field(void*, void* r, void* id) {       \
        std::lock_guard<std::mutex> lk(S().mu);                           \
        Value v = GetFieldVal(r, id, "GetStatic" #NAME "Field");          \
        return CONV;                                                      \
    }
FAKEJNI_GETFIELD(Object, void*, v.ref)
FAKEJNI_GETFIELD(Boolean, uint8_t, (uint8_t)(v.i != 0))
FAKEJNI_GETFIELD(Byte, int8_t, (int8_t)v.i)
FAKEJNI_GETFIELD(Char, uint16_t, (uint16_t)v.i)
FAKEJNI_GETFIELD(Short, int16_t, (int16_t)v.i)
FAKEJNI_GETFIELD(Int, int32_t, (int32_t)v.i)
FAKEJNI_GETFIELD(Long, int64_t, v.i)
FAKEJNI_GETFIELD(Float, float, (float)v.d)
FAKEJNI_GETFIELD(Double, double, v.d)
#undef FAKEJNI_GETFIELD
#define FAKEJNI_SETFIELD(NAME, T, MK)                                     \
    inline void FnSet##NAME##Field(void*, void* r, void* id, T x) {       \
        std::lock_guard<std::mutex> lk(S().mu);                           \
        Value v; MK; SetFieldVal(r, id, v, "Set" #NAME "Field");          \
    }                                                                     \
    inline void FnSetStatic##NAME##Field(void*, void* r, void* id, T x) { \
        std::lock_guard<std::mutex> lk(S().mu);                           \
        Value v; MK; SetFieldVal(r, id, v, "SetStatic" #NAME "Field");    \
    }
FAKEJNI_SETFIELD(Object, void*, v.type = Value::kObj; v.ref = (Ref*)x)
FAKEJNI_SETFIELD(Boolean, uint8_t, v.type = Value::kBool; v.i = x)
FAKEJNI_SETFIELD(Byte, int8_t, v.type = Value::kInt; v.i = x)
FAKEJNI_SETFIELD(Char, uint16_t, v.type = Value::kInt; v.i = x)
FAKEJNI_SETFIELD(Short, int16_t, v.type = Value::kInt; v.i = x)
FAKEJNI_SETFIELD(Int, int32_t, v.type = Value::kInt; v.i = x)
FAKEJNI_SETFIELD(Long, int64_t, v.type = Value::kLong; v.i = x)
FAKEJNI_SETFIELD(Float, float, v.type = Value::kFloat; v.d = x)
FAKEJNI_SETFIELD(Double, double, v.type = Value::kDouble; v.d = x)
#undef FAKEJNI_SETFIELD

// ---- objek / ref / string / array ----
inline int32_t FnGetVersion(void*) {
    std::lock_guard<std::mutex> lk(S().mu);
    LogLine("GetVersion|->0x10006");
    return kJniVersion16;
}
inline void* FnNewObjectV(void*, void* clsH, void* idH, va_list ap) {
    std::lock_guard<std::mutex> lk(S().mu);
    NotePending("NewObjectV");
    Obj* c = Deref(clsH, "NewObjectV");
    Id* id = static_cast<Id*>(idH);
    auto args = id ? ArgsFromVa(id->sig, ap) : std::vector<Value>();
    std::string line = "NewObjectV|" + (c ? c->cls : std::string("(null)")) +
                       (id ? id->sig : "") + "|";
    std::vector<std::string> types = id ? ArgTypes(id->sig, nullptr)
                                        : std::vector<std::string>();
    for (size_t i = 0; i < args.size(); ++i) {
        if (i) line += ",";
        line += FmtValue(args[i], i < types.size() ? types[i] : "?");
    }
    Obj* o = NewObj(Obj::kObject, c ? c->cls : "(null)");
    Ref* r = NewRef(o, 1);
    LogLine(line + "|->" + Describe(r));
    return r;
}
inline void* FnNewObject(void* e, void* c, void* id, ...) {
    va_list ap; va_start(ap, id);
    void* r = FnNewObjectV(e, c, id, ap);
    va_end(ap);
    return r;
}
inline void* FnNewObjectA(void*, void* clsH, void* idH, const JValue* a) {
    std::lock_guard<std::mutex> lk(S().mu);
    NotePending("NewObjectA");
    Obj* c = Deref(clsH, "NewObjectA");
    Id* id = static_cast<Id*>(idH);
    auto args = id ? ArgsFromA(id->sig, a) : std::vector<Value>();
    Obj* o = NewObj(Obj::kObject, c ? c->cls : "(null)");
    Ref* r = NewRef(o, 1);
    LogLine("NewObjectA|" + (c ? c->cls : std::string("(null)")) +
            "|argc=" + std::to_string(args.size()) + "|->" + Describe(r));
    return r;
}
inline void* FnAllocObject(void*, void* clsH) {
    std::lock_guard<std::mutex> lk(S().mu);
    Obj* c = Deref(clsH, "AllocObject");
    Ref* r = NewRef(NewObj(Obj::kObject, c ? c->cls : "(null)"), 1);
    LogLine("AllocObject|" + Describe(r));
    return r;
}
inline void* FnGetObjectClass(void*, void* r) {
    std::lock_guard<std::mutex> lk(S().mu);
    Obj* o = Deref(r, "GetObjectClass");
    LogLine("GetObjectClass|" + Describe(static_cast<Ref*>(r)));
    return o ? ClassRef(o->cls) : nullptr;
}
inline uint8_t FnIsInstanceOf(void*, void* r, void* clsH) {
    std::lock_guard<std::mutex> lk(S().mu);
    Obj* o = Deref(r, "IsInstanceOf");
    Obj* c = Deref(clsH, "IsInstanceOf");
    // Tanpa hierarki lengkap: cocok persis atau Object = true.
    bool ok = o && c && (o->cls == c->cls || c->cls == "java/lang/Object");
    LogLine("IsInstanceOf|" + Describe(static_cast<Ref*>(r)) + "|" +
            (c ? c->cls : std::string("null")) + "|->" + (ok ? "true" : "false"));
    return ok ? 1 : 0;
}
inline void* FnNewRefKind(void* r, int kind, const char* what) {
    std::lock_guard<std::mutex> lk(S().mu);
    Obj* o = Deref(r, what);
    LogLine(std::string(what) + "|" + Describe(static_cast<Ref*>(r)));
    return o ? NewRef(o, kind) : nullptr;
}
inline void* FnNewGlobalRef(void*, void* r) { return FnNewRefKind(r, 2, "NewGlobalRef"); }
inline void* FnNewLocalRef(void*, void* r) { return FnNewRefKind(r, 1, "NewLocalRef"); }
inline void* FnNewWeakGlobalRef(void*, void* r) { return FnNewRefKind(r, 3, "NewWeakGlobalRef"); }
inline void FnDeleteRef(void* r, const char* what) {
    std::lock_guard<std::mutex> lk(S().mu);
    LogLine(std::string(what) + "|" + Describe(static_cast<Ref*>(r)));
    if (r) static_cast<Ref*>(r)->alive = false;
}
inline void FnDeleteLocalRef(void*, void* r) { FnDeleteRef(r, "DeleteLocalRef"); }
inline void FnDeleteGlobalRef(void*, void* r) { FnDeleteRef(r, "DeleteGlobalRef"); }
inline void FnDeleteWeakGlobalRef(void*, void* r) { FnDeleteRef(r, "DeleteWeakGlobalRef"); }
inline uint8_t FnIsSameObject(void*, void* a, void* b) {
    std::lock_guard<std::mutex> lk(S().mu);
    bool same = (a == b) ||
                (a && b && static_cast<Ref*>(a)->obj ==
                               static_cast<Ref*>(b)->obj);
    LogLine("IsSameObject|" + Describe(static_cast<Ref*>(a)) + "|" +
            Describe(static_cast<Ref*>(b)) + "|->" + (same ? "true" : "false"));
    return same ? 1 : 0;
}
inline int32_t FnPushLocalFrame(void*, int32_t cap) {
    std::lock_guard<std::mutex> lk(S().mu);
    LogLine("PushLocalFrame|" + std::to_string(cap));
    return kJniOk;
}
inline void* FnPopLocalFrame(void*, void* r) {
    std::lock_guard<std::mutex> lk(S().mu);
    LogLine("PopLocalFrame|" + Describe(static_cast<Ref*>(r)));
    return r;  // ref lokal tidak benar-benar dibebaskan (token)
}
inline int32_t FnEnsureLocalCapacity(void*, int32_t cap) {
    std::lock_guard<std::mutex> lk(S().mu);
    LogLine("EnsureLocalCapacity|" + std::to_string(cap));
    return kJniOk;
}
inline int32_t FnGetObjectRefType(void*, void* r) {
    std::lock_guard<std::mutex> lk(S().mu);
    int32_t t = r ? static_cast<Ref*>(r)->kind : 0;  // 1 local 2 global 3 weak
    LogLine("GetObjectRefType|" + Describe(static_cast<Ref*>(r)) + "|" +
            std::to_string(t));
    return t;
}
inline void* FnNewStringUTF(void*, const char* s) {
    std::lock_guard<std::mutex> lk(S().mu);
    NotePending("NewStringUTF");
    Obj* o = NewObj(Obj::kString, "java/lang/String");
    o->str = s ? s : "";
    Ref* r = NewRef(o, 1);
    LogLine("NewStringUTF|\"" + o->str + "\"|->" + Describe(r));
    return r;
}
inline const char* FnGetStringUTFChars(void*, void* r, uint8_t* isCopy) {
    std::lock_guard<std::mutex> lk(S().mu);
    Obj* o = Deref(r, "GetStringUTFChars");
    if (isCopy) *isCopy = 0;
    LogLine("GetStringUTFChars|" + Describe(static_cast<Ref*>(r)));
    return o ? o->str.c_str() : "";
}
inline void FnReleaseStringUTFChars(void*, void* r, const char*) {
    std::lock_guard<std::mutex> lk(S().mu);
    LogLine("ReleaseStringUTFChars|" + Describe(static_cast<Ref*>(r)));
}
inline int32_t FnGetStringUTFLength(void*, void* r) {
    std::lock_guard<std::mutex> lk(S().mu);
    Obj* o = Deref(r, "GetStringUTFLength");
    int32_t n = o ? (int32_t)o->str.size() : 0;
    LogLine("GetStringUTFLength|" + std::to_string(n));
    return n;
}
inline int32_t FnGetStringLength(void*, void* r) {
    return FnGetStringUTFLength(nullptr, r);
}
inline void FnGetStringUTFRegion(void*, void* r, int32_t start,
                                 int32_t len, char* buf) {
    std::lock_guard<std::mutex> lk(S().mu);
    Obj* o = Deref(r, "GetStringUTFRegion");
    std::string s = o ? o->str.substr((size_t)start, (size_t)len) : "";
    if (buf) std::memcpy(buf, s.data(), s.size());
    LogLine("GetStringUTFRegion|" + std::to_string(start) + "," +
            std::to_string(len));
}
inline int32_t FnGetArrayLength(void*, void* r) {
    std::lock_guard<std::mutex> lk(S().mu);
    Obj* o = Deref(r, "GetArrayLength");
    int32_t n = 0;
    if (o) n = (int32_t)(o->kind == Obj::kIntArray ? o->ints.size()
                         : o->kind == Obj::kFloatArray ? o->floats.size()
                         : o->kind == Obj::kObjectArray ? o->elems.size()
                                                        : o->bytes.size());
    LogLine("GetArrayLength|" + Describe(static_cast<Ref*>(r)) + "|" +
            std::to_string(n));
    return n;
}
inline void* NewArray(Obj::Kind kind, const char* cls, int32_t n,
                      const char* what) {
    std::lock_guard<std::mutex> lk(S().mu);
    NotePending(what);
    Obj* o = NewObj(kind, cls);
    if (n > 0) {
        if (kind == Obj::kIntArray) o->ints.assign((size_t)n, 0);
        else if (kind == Obj::kFloatArray) o->floats.assign((size_t)n, 0.f);
        else if (kind == Obj::kObjectArray) o->elems.assign((size_t)n, nullptr);
        else o->bytes.assign((size_t)n, 0);
    }
    Ref* r = NewRef(o, 1);
    LogLine(std::string(what) + "|" + std::to_string(n) + "|->" + Describe(r));
    return r;
}
inline void* FnNewByteArray(void*, int32_t n) { return NewArray(Obj::kByteArray, "[B", n, "NewByteArray"); }
inline void* FnNewBooleanArray(void*, int32_t n) { return NewArray(Obj::kBoolArray, "[Z", n, "NewBooleanArray"); }
inline void* FnNewIntArray(void*, int32_t n) { return NewArray(Obj::kIntArray, "[I", n, "NewIntArray"); }
inline void* FnNewFloatArray(void*, int32_t n) { return NewArray(Obj::kFloatArray, "[F", n, "NewFloatArray"); }
inline void* FnNewObjectArray(void*, int32_t n, void* clsH, void* init) {
    void* r = NewArray(Obj::kObjectArray, "[Ljava/lang/Object;", n,
                       "NewObjectArray");
    std::lock_guard<std::mutex> lk(S().mu);
    Obj* c = Deref(clsH, "NewObjectArray");
    Obj* o = Deref(r, "NewObjectArray");
    if (o && c) o->cls = "[L" + c->cls + ";";
    if (o && init)
        for (auto& e : o->elems) e = static_cast<Ref*>(init);
    return r;
}
inline void* FnGetObjectArrayElement(void*, void* r, int32_t i) {
    std::lock_guard<std::mutex> lk(S().mu);
    Obj* o = Deref(r, "GetObjectArrayElement");
    Ref* e = (o && i >= 0 && (size_t)i < o->elems.size()) ? o->elems[i] : nullptr;
    LogLine("GetObjectArrayElement|" + Describe(static_cast<Ref*>(r)) +
            "[" + std::to_string(i) + "]|->" + Describe(e));
    return e;
}
inline void FnSetObjectArrayElement(void*, void* r, int32_t i, void* v) {
    std::lock_guard<std::mutex> lk(S().mu);
    Obj* o = Deref(r, "SetObjectArrayElement");
    if (o && i >= 0 && (size_t)i < o->elems.size())
        o->elems[i] = static_cast<Ref*>(v);
    LogLine("SetObjectArrayElement|" + Describe(static_cast<Ref*>(r)) +
            "[" + std::to_string(i) + "]=" + Describe(static_cast<Ref*>(v)));
}
// Elements/critical: salinan checkout; Release mode 0/JNI_COMMIT
// menyalin balik, JNI_ABORT(2) membuang — persis kontrak JNI.
inline void* Checkout(void* r, const char* what) {
    Obj* o = Deref(r, what);
    if (!o) return nullptr;
    std::vector<uint8_t> buf;
    if (o->kind == Obj::kIntArray)
        buf.assign((uint8_t*)o->ints.data(),
                   (uint8_t*)o->ints.data() + o->ints.size() * 4);
    else if (o->kind == Obj::kFloatArray)
        buf.assign((uint8_t*)o->floats.data(),
                   (uint8_t*)o->floats.data() + o->floats.size() * 4);
    else buf = o->bytes;
    auto it = S().checkouts.emplace((void*)o, std::move(buf)).first;
    void* p = it->second.empty() ? (void*)o : (void*)it->second.data();
    if (p != (void*)o) {  // kunci = pointer salinan yang dikembalikan
        auto node = S().checkouts.extract(it);
        node.key() = p;
        S().checkouts.insert(std::move(node));
    }
    LogLine(std::string(what) + "|" + Describe(static_cast<Ref*>(r)));
    return p;
}
inline void Checkin(void* r, void* p, int32_t mode, const char* what) {
    Obj* o = Deref(r, what);
    auto it = S().checkouts.find(p);
    if (o && it != S().checkouts.end() && mode != 2) {
        if (o->kind == Obj::kIntArray)
            std::memcpy(o->ints.data(), it->second.data(),
                        std::min(o->ints.size() * 4, it->second.size()));
        else if (o->kind == Obj::kFloatArray)
            std::memcpy(o->floats.data(), it->second.data(),
                        std::min(o->floats.size() * 4, it->second.size()));
        else o->bytes = it->second;
    }
    if (it != S().checkouts.end() && mode != 1) S().checkouts.erase(it);
    LogLine(std::string(what) + "|" + Describe(static_cast<Ref*>(r)) +
            "|mode=" + std::to_string(mode) +
            (o && o->kind == Obj::kByteArray ? "|" + HexBytes(o->bytes) : ""));
}
inline void* FnGetByteArrayElements(void*, void* r, uint8_t* c) {
    std::lock_guard<std::mutex> lk(S().mu);
    if (c) *c = 1;
    return Checkout(r, "GetByteArrayElements");
}
inline void* FnGetBooleanArrayElements(void*, void* r, uint8_t* c) {
    std::lock_guard<std::mutex> lk(S().mu);
    if (c) *c = 1;
    return Checkout(r, "GetBooleanArrayElements");
}
inline void* FnGetIntArrayElements(void*, void* r, uint8_t* c) {
    std::lock_guard<std::mutex> lk(S().mu);
    if (c) *c = 1;
    return Checkout(r, "GetIntArrayElements");
}
inline void* FnGetFloatArrayElements(void*, void* r, uint8_t* c) {
    std::lock_guard<std::mutex> lk(S().mu);
    if (c) *c = 1;
    return Checkout(r, "GetFloatArrayElements");
}
inline void* FnGetPrimitiveArrayCritical(void*, void* r, uint8_t* c) {
    std::lock_guard<std::mutex> lk(S().mu);
    if (c) *c = 1;
    return Checkout(r, "GetPrimitiveArrayCritical");
}
inline void FnReleaseByteArrayElements(void*, void* r, void* p, int32_t m) {
    std::lock_guard<std::mutex> lk(S().mu);
    Checkin(r, p, m, "ReleaseByteArrayElements");
}
inline void FnReleaseBooleanArrayElements(void*, void* r, void* p, int32_t m) {
    std::lock_guard<std::mutex> lk(S().mu);
    Checkin(r, p, m, "ReleaseBooleanArrayElements");
}
inline void FnReleaseIntArrayElements(void*, void* r, void* p, int32_t m) {
    std::lock_guard<std::mutex> lk(S().mu);
    Checkin(r, p, m, "ReleaseIntArrayElements");
}
inline void FnReleaseFloatArrayElements(void*, void* r, void* p, int32_t m) {
    std::lock_guard<std::mutex> lk(S().mu);
    Checkin(r, p, m, "ReleaseFloatArrayElements");
}
inline void FnReleasePrimitiveArrayCritical(void*, void* r, void* p, int32_t m) {
    std::lock_guard<std::mutex> lk(S().mu);
    Checkin(r, p, m, "ReleasePrimitiveArrayCritical");
}
inline void Region(void* r, int32_t start, int32_t len, void* buf,
                   bool set, const char* what) {
    Obj* o = Deref(r, what);
    if (o && buf && start >= 0 && len >= 0) {
        uint8_t* base = o->kind == Obj::kIntArray ? (uint8_t*)o->ints.data()
                        : o->kind == Obj::kFloatArray ? (uint8_t*)o->floats.data()
                                                      : o->bytes.data();
        size_t elem = (o->kind == Obj::kIntArray ||
                       o->kind == Obj::kFloatArray) ? 4 : 1;
        if (set) std::memcpy(base + (size_t)start * elem, buf,
                             (size_t)len * elem);
        else std::memcpy(buf, base + (size_t)start * elem,
                         (size_t)len * elem);
    }
    LogLine(std::string(what) + "|" + Describe(static_cast<Ref*>(r)) +
            "|" + std::to_string(start) + "," + std::to_string(len) +
            (o && o->kind == Obj::kByteArray ? "|" + HexBytes(o->bytes) : ""));
}
inline void FnGetByteArrayRegion(void*, void* r, int32_t s, int32_t l, void* b) {
    std::lock_guard<std::mutex> lk(S().mu); Region(r, s, l, b, false, "GetByteArrayRegion");
}
inline void FnSetByteArrayRegion(void*, void* r, int32_t s, int32_t l, void* b) {
    std::lock_guard<std::mutex> lk(S().mu); Region(r, s, l, b, true, "SetByteArrayRegion");
}
inline void FnGetBooleanArrayRegion(void*, void* r, int32_t s, int32_t l, void* b) {
    std::lock_guard<std::mutex> lk(S().mu); Region(r, s, l, b, false, "GetBooleanArrayRegion");
}
inline void FnSetBooleanArrayRegion(void*, void* r, int32_t s, int32_t l, void* b) {
    std::lock_guard<std::mutex> lk(S().mu); Region(r, s, l, b, true, "SetBooleanArrayRegion");
}
inline void FnGetIntArrayRegion(void*, void* r, int32_t s, int32_t l, void* b) {
    std::lock_guard<std::mutex> lk(S().mu); Region(r, s, l, b, false, "GetIntArrayRegion");
}
inline void FnSetIntArrayRegion(void*, void* r, int32_t s, int32_t l, void* b) {
    std::lock_guard<std::mutex> lk(S().mu); Region(r, s, l, b, true, "SetIntArrayRegion");
}
inline void FnGetFloatArrayRegion(void*, void* r, int32_t s, int32_t l, void* b) {
    std::lock_guard<std::mutex> lk(S().mu); Region(r, s, l, b, false, "GetFloatArrayRegion");
}
inline void FnSetFloatArrayRegion(void*, void* r, int32_t s, int32_t l, void* b) {
    std::lock_guard<std::mutex> lk(S().mu); Region(r, s, l, b, true, "SetFloatArrayRegion");
}

// ---- exception / RegisterNatives / monitor ----
inline int32_t FnThrow(void*, void* r) {
    std::lock_guard<std::mutex> lk(S().mu);
    Obj* o = Deref(r, "Throw");
    S().pending = o ? o->cls : "java/lang/Throwable";
    LogLine("Throw|" + S().pending);
    return kJniOk;
}
inline int32_t FnThrowNew(void*, void* clsH, const char* msg) {
    std::lock_guard<std::mutex> lk(S().mu);
    Obj* c = Deref(clsH, "ThrowNew");
    S().pending = (c ? c->cls : std::string("java/lang/Throwable")) +
                  ":" + (msg ? msg : "");
    LogLine("ThrowNew|" + S().pending);
    return kJniOk;
}
inline void* FnExceptionOccurred(void*) {
    std::lock_guard<std::mutex> lk(S().mu);
    LogLine("ExceptionOccurred|" +
            (S().pending.empty() ? std::string("null") : S().pending));
    if (S().pending.empty()) return nullptr;
    Obj* o = NewObj(Obj::kThrowable,
                    S().pending.substr(0, S().pending.find(':')));
    return NewRef(o, 1);
}
inline void FnExceptionDescribe(void*) {
    std::lock_guard<std::mutex> lk(S().mu);
    LogLine("ExceptionDescribe|" +
            (S().pending.empty() ? std::string("(none)") : S().pending));
}
inline void FnExceptionClear(void*) {
    std::lock_guard<std::mutex> lk(S().mu);
    LogLine("ExceptionClear|" +
            (S().pending.empty() ? std::string("(none)") : S().pending));
    S().pending.clear();
}
inline uint8_t FnExceptionCheck(void*) {
    std::lock_guard<std::mutex> lk(S().mu);
    LogLine(std::string("ExceptionCheck|") +
            (S().pending.empty() ? "false" : "true"));
    return S().pending.empty() ? 0 : 1;
}
inline void FnFatalError(void*, const char* msg) {
    std::lock_guard<std::mutex> lk(S().mu);
    S().flags |= kFlagFatal;
    LogLine(std::string("FatalError|") + (msg ? msg : ""));
    // ART abort; fake mencatat dan kembali agar case bisa gagal
    // bersih lewat flag, bukan crash child tanpa log.
}
struct NativeMethod { const char* name; const char* sig; void* fn; };
inline int32_t FnRegisterNatives(void*, void* clsH,
                                 const NativeMethod* m, int32_t n) {
    std::lock_guard<std::mutex> lk(S().mu);
    NotePending("RegisterNatives");
    Obj* c = Deref(clsH, "RegisterNatives");
    std::string cls = c ? c->cls : "(null)";
    for (int32_t i = 0; i < n; ++i) {
        // Pointer fn TIDAK masuk log (beda orig/rev); adapter
        // membandingkan tabel nama+sig lalu memanggil fn tiap sisi.
        LogLine("RegisterNatives|" + cls + "." + m[i].name + m[i].sig);
        S().natives.push_back({cls, m[i].name, m[i].sig, m[i].fn});
    }
    return kJniOk;
}
inline int32_t FnUnregisterNatives(void*, void* clsH) {
    std::lock_guard<std::mutex> lk(S().mu);
    Obj* c = Deref(clsH, "UnregisterNatives");
    LogLine("UnregisterNatives|" + (c ? c->cls : std::string("null")));
    return kJniOk;
}
inline int32_t FnMonitor(void* r, const char* what) {
    std::lock_guard<std::mutex> lk(S().mu);
    LogLine(std::string(what) + "|" + Describe(static_cast<Ref*>(r)));
    return kJniOk;
}
inline int32_t FnMonitorEnter(void*, void* r) { return FnMonitor(r, "MonitorEnter"); }
inline int32_t FnMonitorExit(void*, void* r) { return FnMonitor(r, "MonitorExit"); }
inline int32_t FnGetJavaVM(void*, void** out) {
    std::lock_guard<std::mutex> lk(S().mu);
    LogLine("GetJavaVM");
    if (out) *out = S().vmPtr;
    return kJniOk;
}

// ---- JavaVM ----
inline int32_t FnVmAttach(void*, void** penv, void*) {
    std::lock_guard<std::mutex> lk(S().mu);
    int ord = ThreadOrd();
    S().attached[std::this_thread::get_id()] = true;
    if (penv) *penv = S().envPtr;  // env bersama + mutex (lihat .md)
    LogLine("AttachCurrentThread|t" + std::to_string(ord));
    return kJniOk;
}
inline int32_t FnVmDetach(void*) {
    std::lock_guard<std::mutex> lk(S().mu);
    int ord = ThreadOrd();
    S().attached[std::this_thread::get_id()] = false;
    LogLine("DetachCurrentThread|t" + std::to_string(ord));
    return kJniOk;
}
inline int32_t FnVmGetEnv(void*, void** penv, int32_t version) {
    std::lock_guard<std::mutex> lk(S().mu);
    bool att = S().attached[std::this_thread::get_id()];
    LogLine("GetEnv|ver=" + std::to_string(version) +
            (att ? "|OK" : "|EDETACHED"));
    if (version > kJniVersion16) return kJniEVersion;
    if (!att) return kJniEDetached;
    if (penv) *penv = S().envPtr;
    return kJniOk;
}
inline int32_t FnVmDestroy(void*) {
    std::lock_guard<std::mutex> lk(S().mu);
    LogLine("DestroyJavaVM");
    return kJniOk;
}

// ---- trap slot tak terimplementasi: tercatat, flag, return 0 ----
template <int N>
inline void* TrapSlot(void*, ...) {
    std::lock_guard<std::mutex> lk(S().mu);
    S().flags |= kFlagUnknownSlot;
    LogLine("UNKNOWN-SLOT|" + std::to_string(N));
    return nullptr;
}
template <int... Ns>
inline void FillTraps(void** t, std::integer_sequence<int, Ns...>) {
    (void)std::initializer_list<int>{
        (t[Ns] = (void*)&TrapSlot<Ns>, 0)...};
}

struct FakeEnv { const void* const* functions; };
struct FakeVm { const void* const* functions; };
inline void* g_envTable[kSlotCount];
inline void* g_vmTable[kVmSlotCount];
inline FakeEnv g_env{g_envTable};
inline FakeVm g_vm{g_vmTable};

inline void Install() {
    static bool done = false;
    if (done) return;
    done = true;
    FillTraps(g_envTable, std::make_integer_sequence<int, kSlotCount>());
    FillTraps(g_vmTable, std::make_integer_sequence<int, kVmSlotCount>());
    auto put = [](int slot, void* fn) { g_envTable[slot] = fn; };
    put(kGetVersion, (void*)&FnGetVersion);
    put(kFindClass, (void*)&FnFindClass);
    put(kThrow, (void*)&FnThrow);
    put(kThrowNew, (void*)&FnThrowNew);
    put(kExceptionOccurred, (void*)&FnExceptionOccurred);
    put(kExceptionDescribe, (void*)&FnExceptionDescribe);
    put(kExceptionClear, (void*)&FnExceptionClear);
    put(kFatalError, (void*)&FnFatalError);
    put(kPushLocalFrame, (void*)&FnPushLocalFrame);
    put(kPopLocalFrame, (void*)&FnPopLocalFrame);
    put(kNewGlobalRef, (void*)&FnNewGlobalRef);
    put(kDeleteGlobalRef, (void*)&FnDeleteGlobalRef);
    put(kDeleteLocalRef, (void*)&FnDeleteLocalRef);
    put(kIsSameObject, (void*)&FnIsSameObject);
    put(kNewLocalRef, (void*)&FnNewLocalRef);
    put(kEnsureLocalCapacity, (void*)&FnEnsureLocalCapacity);
    put(kAllocObject, (void*)&FnAllocObject);
    put(kNewObject, (void*)&FnNewObject);
    put(kNewObjectV, (void*)&FnNewObjectV);
    put(kNewObjectA, (void*)&FnNewObjectA);
    put(kGetObjectClass, (void*)&FnGetObjectClass);
    put(kIsInstanceOf, (void*)&FnIsInstanceOf);
    put(kGetMethodID, (void*)&FnGetMethodID);
    put(kCallObject, (void*)&FnCallObject);
    put(kCallObject + 1, (void*)&FnCallObjectV);
    put(kCallObject + 2, (void*)&FnCallObjectA);
    put(kCallBoolean, (void*)&FnCallBoolean);
    put(kCallBoolean + 1, (void*)&FnCallBooleanV);
    put(kCallBoolean + 2, (void*)&FnCallBooleanA);
    put(kCallByte, (void*)&FnCallByte);
    put(kCallByte + 1, (void*)&FnCallByteV);
    put(kCallByte + 2, (void*)&FnCallByteA);
    put(kCallChar, (void*)&FnCallChar);
    put(kCallChar + 1, (void*)&FnCallCharV);
    put(kCallChar + 2, (void*)&FnCallCharA);
    put(kCallShort, (void*)&FnCallShort);
    put(kCallShort + 1, (void*)&FnCallShortV);
    put(kCallShort + 2, (void*)&FnCallShortA);
    put(kCallInt, (void*)&FnCallInt);
    put(kCallInt + 1, (void*)&FnCallIntV);
    put(kCallInt + 2, (void*)&FnCallIntA);
    put(kCallLong, (void*)&FnCallLong);
    put(kCallLong + 1, (void*)&FnCallLongV);
    put(kCallLong + 2, (void*)&FnCallLongA);
    put(kCallFloat, (void*)&FnCallFloat);
    put(kCallFloat + 1, (void*)&FnCallFloatV);
    put(kCallFloat + 2, (void*)&FnCallFloatA);
    put(kCallDouble, (void*)&FnCallDouble);
    put(kCallDouble + 1, (void*)&FnCallDoubleV);
    put(kCallDouble + 2, (void*)&FnCallDoubleA);
    put(kCallVoid, (void*)&FnCallVoid);
    put(kCallVoid + 1, (void*)&FnCallVoidV);
    put(kCallVoid + 2, (void*)&FnCallVoidA);
    put(kCallNonvirtualObject, (void*)&FnCallNonvirtualObject);
    put(kCallNonvirtualObject + 1, (void*)&FnCallNonvirtualObjectV);
    put(kCallNonvirtualObject + 2, (void*)&FnCallNonvirtualObjectA);
    put(kCallNonvirtualInt, (void*)&FnCallNonvirtualInt);
    put(kCallNonvirtualInt + 1, (void*)&FnCallNonvirtualIntV);
    put(kCallNonvirtualInt + 2, (void*)&FnCallNonvirtualIntA);
    put(kCallNonvirtualVoid, (void*)&FnCallNonvirtualVoid);
    put(kCallNonvirtualVoid + 1, (void*)&FnCallNonvirtualVoidV);
    put(kCallNonvirtualVoid + 2, (void*)&FnCallNonvirtualVoidA);
    put(kGetFieldID, (void*)&FnGetFieldID);
#define FAKEJNI_PUT_FIELD(NAME, SLOT)                                     \
    put(SLOT, (void*)&FnGet##NAME##Field);                                \
    put(SLOT + 9, (void*)&FnSet##NAME##Field);                            \
    put(SLOT + 50, (void*)&FnGetStatic##NAME##Field);                     \
    put(SLOT + 59, (void*)&FnSetStatic##NAME##Field)
    // GetObjectField=95; Set*=+9, GetStatic*=+50, SetStatic*=+59.
    FAKEJNI_PUT_FIELD(Object, kGetObjectField);
    FAKEJNI_PUT_FIELD(Boolean, kGetBooleanField);
    FAKEJNI_PUT_FIELD(Byte, kGetByteField);
    FAKEJNI_PUT_FIELD(Char, kGetCharField);
    FAKEJNI_PUT_FIELD(Short, kGetShortField);
    FAKEJNI_PUT_FIELD(Int, kGetIntField);
    FAKEJNI_PUT_FIELD(Long, kGetLongField);
    FAKEJNI_PUT_FIELD(Float, kGetFloatField);
    FAKEJNI_PUT_FIELD(Double, kGetDoubleField);
#undef FAKEJNI_PUT_FIELD
    put(kGetStaticMethodID, (void*)&FnGetStaticMethodID);
    put(kCallStaticObject, (void*)&FnCallStaticObject);
    put(kCallStaticObject + 1, (void*)&FnCallStaticObjectV);
    put(kCallStaticObject + 2, (void*)&FnCallStaticObjectA);
    put(kCallStaticBoolean, (void*)&FnCallStaticBoolean);
    put(kCallStaticBoolean + 1, (void*)&FnCallStaticBooleanV);
    put(kCallStaticBoolean + 2, (void*)&FnCallStaticBooleanA);
    put(kCallStaticInt, (void*)&FnCallStaticInt);
    put(kCallStaticInt + 1, (void*)&FnCallStaticIntV);
    put(kCallStaticInt + 2, (void*)&FnCallStaticIntA);
    put(kCallStaticVoid, (void*)&FnCallStaticVoid);
    put(kGetStaticFieldID, (void*)&FnGetStaticFieldID);
    put(kNewStringUTF, (void*)&FnNewStringUTF);
    put(kGetStringUTFLength, (void*)&FnGetStringUTFLength);
    put(kGetStringUTFChars, (void*)&FnGetStringUTFChars);
    put(kReleaseStringUTFChars, (void*)&FnReleaseStringUTFChars);
    put(kGetStringLength, (void*)&FnGetStringLength);
    put(kGetStringUTFRegion, (void*)&FnGetStringUTFRegion);
    put(kGetArrayLength, (void*)&FnGetArrayLength);
    put(kNewObjectArray, (void*)&FnNewObjectArray);
    put(kGetObjectArrayElement, (void*)&FnGetObjectArrayElement);
    put(kSetObjectArrayElement, (void*)&FnSetObjectArrayElement);
    put(kNewBooleanArray, (void*)&FnNewBooleanArray);
    put(kNewByteArray, (void*)&FnNewByteArray);
    put(kNewIntArray, (void*)&FnNewIntArray);
    put(kNewFloatArray, (void*)&FnNewFloatArray);
    put(kGetBooleanArrayElements, (void*)&FnGetBooleanArrayElements);
    put(kGetByteArrayElements, (void*)&FnGetByteArrayElements);
    put(kGetIntArrayElements, (void*)&FnGetIntArrayElements);
    put(kGetFloatArrayElements, (void*)&FnGetFloatArrayElements);
    put(kReleaseBooleanArrayElements, (void*)&FnReleaseBooleanArrayElements);
    put(kReleaseByteArrayElements, (void*)&FnReleaseByteArrayElements);
    put(kReleaseIntArrayElements, (void*)&FnReleaseIntArrayElements);
    put(kReleaseFloatArrayElements, (void*)&FnReleaseFloatArrayElements);
    put(kGetBooleanArrayRegion, (void*)&FnGetBooleanArrayRegion);
    put(kGetByteArrayRegion, (void*)&FnGetByteArrayRegion);
    put(kGetIntArrayRegion, (void*)&FnGetIntArrayRegion);
    put(kGetFloatArrayRegion, (void*)&FnGetFloatArrayRegion);
    put(kSetBooleanArrayRegion, (void*)&FnSetBooleanArrayRegion);
    put(kSetByteArrayRegion, (void*)&FnSetByteArrayRegion);
    put(kSetIntArrayRegion, (void*)&FnSetIntArrayRegion);
    put(kSetFloatArrayRegion, (void*)&FnSetFloatArrayRegion);
    put(kRegisterNatives, (void*)&FnRegisterNatives);
    put(kUnregisterNatives, (void*)&FnUnregisterNatives);
    put(kMonitorEnter, (void*)&FnMonitorEnter);
    put(kMonitorExit, (void*)&FnMonitorExit);
    put(kGetJavaVM, (void*)&FnGetJavaVM);
    put(kGetPrimitiveArrayCritical, (void*)&FnGetPrimitiveArrayCritical);
    put(kReleasePrimitiveArrayCritical,
        (void*)&FnReleasePrimitiveArrayCritical);
    put(kNewWeakGlobalRef, (void*)&FnNewWeakGlobalRef);
    put(kDeleteWeakGlobalRef, (void*)&FnDeleteWeakGlobalRef);
    put(kExceptionCheck, (void*)&FnExceptionCheck);
    put(kGetObjectRefType, (void*)&FnGetObjectRefType);
    g_vmTable[3] = (void*)&FnVmDestroy;
    g_vmTable[4] = (void*)&FnVmAttach;
    g_vmTable[5] = (void*)&FnVmDetach;
    g_vmTable[6] = (void*)&FnVmGetEnv;
    g_vmTable[7] = (void*)&FnVmAttach;  // AsDaemon = Attach di fake
    S().envPtr = &g_env;
    S().vmPtr = &g_vm;
    S().attached[std::this_thread::get_id()] = true;
}

// ---- API adapter: Reset + spec + Dump (format = recorder batch17) ----
// Spec per baris: "Kelas.method(sig)=bool:true|int:3|float:1.5|
// str:teks|bytes:0102ff|THROW|null", "miss:Kelas.method(sig)=1".
// Baris rusak -> SPEC-ERROR di log (typo menggagalkan case).
inline void Reset(const char* spec) {
    Install();
    State& st = S();
    std::lock_guard<std::mutex> lk(st.mu);
    st.log.clear(); st.flags = kFlagNone; st.pending.clear();
    st.script.clear(); st.objs.clear(); st.refs.clear();
    st.ids.clear(); st.idIntern.clear(); st.classRefs.clear();
    st.natives.clear(); st.checkouts.clear();
    st.nextOrdinal = 1;
    // threadOrd/attached dipertahankan: thread adapter sama tiap sisi.
    if (!spec) return;
    std::string all = spec;
    size_t pos = 0;
    while (pos < all.size()) {
        size_t nl = all.find('\n', pos);
        std::string line = all.substr(pos, nl == std::string::npos
                                               ? std::string::npos
                                               : nl - pos);
        pos = nl == std::string::npos ? all.size() : nl + 1;
        if (line.empty()) continue;
        size_t eq = line.rfind('=');
        if (eq == std::string::npos) {
            st.flags |= kFlagSpecError;
            LogLine("SPEC-ERROR|" + line);
            continue;
        }
        std::string key = line.substr(0, eq), val = line.substr(eq + 1);
        Value v;
        bool ok = true;
        if (val == "THROW") v.type = Value::kThrow;
        else if (val == "null") v.type = Value::kObj;
        else if (val.rfind("bool:", 0) == 0) {
            v.type = Value::kBool; v.i = val == "bool:true" ? 1 : 0;
            ok = val == "bool:true" || val == "bool:false";
        } else if (val.rfind("int:", 0) == 0) {
            v.type = Value::kInt; v.i = std::stoll(val.substr(4));
        } else if (val.rfind("float:", 0) == 0) {
            v.type = Value::kFloat; v.d = std::stod(val.substr(6));
        } else if (val.rfind("str:", 0) == 0) {
            v.type = Value::kObj;
            Obj* o = NewObj(Obj::kString, "java/lang/String");
            o->str = val.substr(4);
            v.ref = NewRef(o, 1);
        } else if (val.rfind("bytes:", 0) == 0) {
            v.type = Value::kBytes;
            std::string hex = val.substr(6);
            ok = hex.size() % 2 == 0;
            for (size_t i = 0; ok && i + 1 < hex.size(); i += 2)
                v.bytes.push_back((uint8_t)std::stoi(
                    hex.substr(i, 2), nullptr, 16));
        } else if (key.rfind("miss:", 0) == 0) {
            v.type = Value::kMiss;
        } else ok = false;
        if (!ok) {
            st.flags |= kFlagSpecError;
            LogLine("SPEC-ERROR|" + line);
            continue;
        }
        st.script[key].push_back(v);
    }
}
inline std::string Dump() {
    State& st = S();
    std::lock_guard<std::mutex> lk(st.mu);
    std::string out;
    for (const auto& l : st.log) { out += l; out += '\n'; }
    char b[128];
    std::snprintf(b, sizeof b, "END|flags=0x%x|pending=%s\n", st.flags,
                  st.pending.empty() ? "(none)" : st.pending.c_str());
    out += b;
    return out;
}
inline uint32_t Flags() { return S().flags; }
inline FakeEnv* Env() { Install(); return &g_env; }
inline FakeVm* Vm() { Install(); return &g_vm; }
// Receiver semai untuk adapter (globalThiz dsb): objek kelas apa pun
// tanpa lewat log, ordinal deterministik sesudah Reset.
inline void* SeedObject(const char* cls) {
    std::lock_guard<std::mutex> lk(S().mu);
    return NewRef(NewObj(Obj::kObject, cls), 2);
}
inline const std::vector<NativeReg>& Natives() { return S().natives; }
// Penyemaian diam batch26: ID/kelas hasil intern yang sama persis
// dengan jalur lookup (pointer identik dalam satu sisi), tanpa
// baris log — log hanya memuat panggilan target, bukan setup
// adapter. Kelas di luar kontrak dikenal ditolak (nullptr),
// sama seperti FindClass; adapter wajib fail-closed atasnya.
inline void* SeedId(const char* cls, const char* name,
                    const char* sig, bool isStatic, bool isField) {
    if (!cls || !name || !sig || !KnownClass(cls)) return nullptr;
    std::lock_guard<std::mutex> lk(S().mu);
    return InternId(cls, name, sig, isStatic, isField);
}
inline void* SeedClass(const char* cls) {
    if (!cls || !KnownClass(cls)) return nullptr;
    std::lock_guard<std::mutex> lk(S().mu);
    return ClassRef(cls);
}
inline std::string Pending() {
    std::lock_guard<std::mutex> lk(S().mu);
    return S().pending;
}

}  // namespace fakejni
