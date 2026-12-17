package com.evilnathan.gtasareversed.test;

import android.app.Activity;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;

public class MainActivity extends Activity {
    static { System.loadLibrary("dtloader"); }

    private native String nativeRun(String outDir, String libDir, String filter);

    private TextView view;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private File progressFile;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        view = new TextView(this);
        view.setTextSize(13);
        view.setPadding(24, 24, 24, 24);
        ScrollView scroll = new ScrollView(this);
        scroll.addView(view);
        setContentView(scroll);

        File outDir = getExternalFilesDir(null);
        progressFile = new File(outDir, "progress.txt");
        String libDir = getApplicationInfo().nativeLibraryDir;
        String filter = getIntent().getStringExtra("filter");
        if (filter == null) filter = "";
        view.setText("Running differential tests...\nfilter=" + filter + "\nout=" + outDir);
        poll();

        final String f = filter;
        new Thread(() -> {
            String summary = nativeRun(outDir.getAbsolutePath(), libDir, f);
            handler.post(() -> view.setText(summary + "\n\nresults: " +
                    new File(outDir, "results.jsonl").getAbsolutePath()));
        }, "dt-runner").start();
    }

    private void poll() {
        handler.postDelayed(() -> {
            try (BufferedReader r = new BufferedReader(new FileReader(progressFile))) {
                StringBuilder sb = new StringBuilder();
                String line;
                while ((line = r.readLine()) != null) sb.append(line).append('\n');
                if (sb.length() > 0) view.setText(sb.toString());
            } catch (Exception ignored) {}
            poll();
        }, 1000);
    }
}
