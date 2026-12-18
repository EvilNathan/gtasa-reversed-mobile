// DRAFT batch17 - NOT in APK/build. See ../../../../jni-stub-prep.md.
//
// Recording + scripted-return core for the War*/Nv* Java stubs.
// Every stub method logs "seq|Class.method(sig)|arg,arg" here and
// takes its return value from the script queue for that exact key,
// falling back to the stub's deterministic default. The native
// adapter (future work) resets + scripts before each side, dumps
// after each side, and compares orig vs rev logs verbatim; any
// difference in call count, order, or argument value is a failure.
//
// Threading: the fork child is single-threaded for a case, but the
// original code may call from a spawned native thread, so all entry
// points are synchronized. State lives in the parent JVM heap and is
// copied by fork(); child mutations are COW and never reach the
// parent, hence dump() must be read back inside the child (pipe),
// not from the parent after waitpid.
package com.evilnathan.gtasareversed.test.stub;

import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Deque;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

public final class JniStubRecorder {
    private JniStubRecorder() {}

    /** Script marker: the stub call throws instead of returning. */
    public static final Object THROW = new Object();

    private static final List<String> LOG = new ArrayList<>();
    private static final Map<String, Deque<Object>> SCRIPT = new HashMap<>();
    private static int seq = 0;

    /** Clear log + script. Adapter calls this before EACH side with
     *  the identical script re-applied afterwards. */
    public static synchronized void reset() {
        LOG.clear();
        SCRIPT.clear();
        seq = 0;
    }

    /** Queue one scripted return for key (consumed FIFO per call).
     *  Value type must match the stub return type (Boolean, Integer,
     *  Float, String, byte[]); THROW makes the call throw. */
    public static synchronized void script(String key, Object value) {
        SCRIPT.computeIfAbsent(key, k -> new ArrayDeque<>()).addLast(value);
    }

    public static synchronized void scriptThrow(String key) {
        script(key, THROW);
    }

    /** Apply a script spec from the native adapter, one entry per
     *  line: "key=bool:true" | "key=int:3" | "key=float:1.5" |
     *  "key=str:text" | "key=bytes:0102ff" | "key=THROW".
     *  Repeated keys queue in order. Unknown lines are logged as
     *  SPEC-ERROR so a typo fails the case instead of silently
     *  falling back to defaults on both sides. */
    public static synchronized void applySpec(String spec) {
        if (spec == null || spec.isEmpty()) return;
        for (String line : spec.split("\n")) {
            int eq = line.indexOf('=');
            if (eq <= 0) {
                LOG.add("SPEC-ERROR|" + line);
                continue;
            }
            String key = line.substring(0, eq);
            String val = line.substring(eq + 1);
            try {
                if (val.equals("THROW")) script(key, THROW);
                else if (val.startsWith("bool:")) script(key, Boolean.valueOf(val.substring(5)));
                else if (val.startsWith("int:")) script(key, Integer.valueOf(val.substring(4)));
                else if (val.startsWith("float:")) script(key, Float.valueOf(val.substring(6)));
                else if (val.startsWith("str:")) script(key, val.substring(4));
                else if (val.startsWith("bytes:")) script(key, parseHex(val.substring(6)));
                else LOG.add("SPEC-ERROR|" + line);
            } catch (RuntimeException e) {
                LOG.add("SPEC-ERROR|" + line);
            }
        }
    }

    private static byte[] parseHex(String hex) {
        byte[] out = new byte[hex.length() / 2];
        for (int i = 0; i < out.length; i++) {
            out[i] = (byte) Integer.parseInt(hex.substring(2 * i, 2 * i + 2), 16);
        }
        return out;
    }

    /** Whole log, one call per line, in call order. */
    public static synchronized String dump() {
        return String.join("\n", LOG);
    }

    public static synchronized int callCount() {
        return LOG.size();
    }

    // ---- called by stubs -------------------------------------------

    public static synchronized void logOnly(String key, Object... args) {
        Object v = record(key, args);
        if (v == THROW) throw scripted(key);
    }

    public static synchronized boolean bool(String key, boolean def, Object... args) {
        Object v = record(key, args);
        if (v == THROW) throw scripted(key);
        return v instanceof Boolean ? (Boolean) v : def;
    }

    public static synchronized int integer(String key, int def, Object... args) {
        Object v = record(key, args);
        if (v == THROW) throw scripted(key);
        return v instanceof Number ? ((Number) v).intValue() : def;
    }

    public static synchronized float floating(String key, float def, Object... args) {
        Object v = record(key, args);
        if (v == THROW) throw scripted(key);
        return v instanceof Number ? ((Number) v).floatValue() : def;
    }

    public static synchronized String string(String key, String def, Object... args) {
        Object v = record(key, args);
        if (v == THROW) throw scripted(key);
        return v instanceof String ? (String) v : def;
    }

    public static synchronized byte[] bytes(String key, byte[] def, Object... args) {
        Object v = record(key, args);
        if (v == THROW) throw scripted(key);
        // Clone so one side cannot mutate the other's script bytes.
        return v instanceof byte[] ? ((byte[]) v).clone() : def.clone();
    }

    // ---- internals --------------------------------------------------

    private static RuntimeException scripted(String key) {
        return new RuntimeException("JniStubRecorder scripted throw: " + key);
    }

    /** Append the log line and pop the scripted return (or null). */
    private static Object record(String key, Object[] args) {
        StringBuilder sb = new StringBuilder();
        sb.append(seq++).append('|').append(key).append('|');
        for (int i = 0; i < args.length; i++) {
            if (i > 0) sb.append(',');
            sb.append(format(args[i]));
        }
        Deque<Object> q = SCRIPT.get(key);
        Object v = (q == null || q.isEmpty()) ? null : q.pollFirst();
        if (v == THROW) sb.append("|THROW");
        LOG.add(sb.toString());
        return v;
    }

    /** Value formatting: identity-free so orig/rev logs compare equal
     *  when arguments are equal. Objects log as class name only
     *  (never identityHashCode / toString of a live object). */
    static String format(Object a) {
        if (a == null) return "null";
        if (a instanceof String) return '"' + escape((String) a) + '"';
        if (a instanceof byte[]) {
            byte[] b = (byte[]) a;
            StringBuilder sb = new StringBuilder("bytes[").append(b.length).append("]:");
            int n = Math.min(b.length, 16);
            for (int i = 0; i < n; i++) sb.append(String.format("%02x", b[i]));
            if (b.length > n) sb.append("..fnv=").append(fnv(b));
            return sb.toString();
        }
        if (a instanceof Number || a instanceof Boolean || a instanceof Character) {
            return a.toString();
        }
        return "<" + a.getClass().getName() + ">";
    }

    private static long fnv(byte[] b) {
        long h = 0xcbf29ce484222325L;
        for (byte x : b) {
            h ^= (x & 0xff);
            h *= 0x100000001b3L;
        }
        return h;
    }

    private static String escape(String s) {
        return s.replace("\\", "\\\\").replace("\"", "\\\"")
                .replace("\n", "\\n").replace("\r", "\\r").replace("|", "\\|");
    }
}
