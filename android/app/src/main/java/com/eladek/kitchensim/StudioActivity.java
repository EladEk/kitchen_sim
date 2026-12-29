package com.eladek.kitchensim;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.util.Base64;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.webkit.*;
import android.widget.FrameLayout;
import android.widget.Toast;

import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.Collections;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** A packaged, offline origin. No JavaScript interface or network permission. */
public final class StudioActivity extends Activity {
    private static final String HOST = "appassets.androidplatform.net";
    private static final Uri ORIGIN = Uri.parse("https://" + HOST);
    private static final int SAVE = 182;
    private static final int MAX_BASE64 = 32 * 1024 * 1024;
    private final ExecutorService files = Executors.newSingleThreadExecutor();
    private FrameLayout frame;
    private WebView studio;
    private WebMessagePort port;
    private String pendingPng;
    private String page = "/index.html";

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        frame = new FrameLayout(this);
        frame.setBackgroundColor(0xff142724);
        if (Build.VERSION.SDK_INT >= 30) {
            getWindow().setDecorFitsSystemWindows(false);
            frame.setOnApplyWindowInsetsListener((view, insets) -> {
                android.graphics.Insets safe = insets.getInsets(WindowInsets.Type.systemBars()
                        | WindowInsets.Type.displayCutout() | WindowInsets.Type.ime());
                view.setPadding(safe.left, safe.top, safe.right, safe.bottom);
                return WindowInsets.CONSUMED;
            });
        }
        setContentView(frame);
        if (state != null && state.getBoolean("tour")) page = "/tour.html";
        if (Build.VERSION.SDK_INT >= 33) {
            getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                    android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT, this::back);
        }
        startStudio();
    }

    @Override protected void onSaveInstanceState(Bundle out) {
        out.putBoolean("tour", page.equals("/tour.html"));
        super.onSaveInstanceState(out);
    }

    private static boolean local(Uri uri) {
        return "https".equals(uri.getScheme()) && HOST.equals(uri.getAuthority());
    }

    private static boolean screen(Uri uri) {
        return local(uri) && ("/index.html".equals(uri.getPath()) || "/tour.html".equals(uri.getPath()));
    }

    private static String mime(String path) {
        switch (path.substring(path.lastIndexOf('.') + 1)) {
            case "html": return "text/html";
            case "js": case "mjs": return "text/javascript";
            case "css": return "text/css";
            case "json": return "application/json";
            case "wasm": return "application/wasm";
            case "ktx2": return "image/ktx2";
            case "glb": return "model/gltf-binary";
            case "png": return "image/png";
            case "webp": return "image/webp";
            case "jpg": case "jpeg": return "image/jpeg";
            case "svg": return "image/svg+xml";
            case "woff2": return "font/woff2";
            default: return "application/octet-stream";
        }
    }

    private WebResourceResponse resource(WebResourceRequest request) {
        Uri uri = request.getUrl();
        String path = uri.getPath();
        if (local(uri) && "GET".equals(request.getMethod()) && path != null
                && !path.contains("..") && path.indexOf('\\') < 0 && path.indexOf(0) < 0
                && (screen(uri) || path.matches("/(assets|baseline|decoders|materials)/.+"))) {
            try {
                InputStream bytes = getAssets().open(path.substring(1));
                String type = mime(path);
                String encoding = type.startsWith("text/") || type.endsWith("json") ? "UTF-8" : null;
                return new WebResourceResponse(type, encoding, 200, "OK",
                        Collections.singletonMap("Cache-Control", "no-store"), bytes);
            } catch (IOException ignored) { /* unknown packaged path */ }
        }
        return new WebResourceResponse("text/plain", "UTF-8", 404, "Not Found",
                Collections.emptyMap(), new ByteArrayInputStream(new byte[0]));
    }

    private void startStudio() {
        studio = new WebView(this);
        frame.addView(studio);
        studio.setBackgroundColor(0xff142724);
        studio.setOverScrollMode(WebView.OVER_SCROLL_NEVER);
        WebSettings settings = studio.getSettings();
        settings.setJavaScriptEnabled(true);
        settings.setDomStorageEnabled(true);
        settings.setAllowFileAccess(false);
        settings.setAllowContentAccess(false);
        settings.setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
        settings.setGeolocationEnabled(false);
        settings.setSupportMultipleWindows(false);
        studio.setWebChromeClient(new WebChromeClient());
        studio.setWebViewClient(new WebViewClient() {
            @Override public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest r) {
                return !r.isForMainFrame() || !screen(r.getUrl());
            }
            @Override public WebResourceResponse shouldInterceptRequest(WebView view, WebResourceRequest r) {
                return resource(r);
            }
            @Override public void onPageFinished(WebView view, String url) {
                Uri uri = Uri.parse(url);
                if (!screen(uri) || view != studio || !url.equals(view.getUrl())) return;
                page = uri.getPath();
                if (port != null) port.close();
                WebMessagePort[] pair = view.createWebMessageChannel();
                port = pair[0];
                port.setWebMessageCallback(new WebMessagePort.WebMessageCallback() {
                    @Override public void onMessage(WebMessagePort source, WebMessage msg) {
                        if (source == port) saveImage(msg.getData());
                    }
                });
                view.postWebMessage(new WebMessage("studio-export", new WebMessagePort[]{pair[1]}), ORIGIN);
            }
            @Override public boolean onRenderProcessGone(WebView view, RenderProcessGoneDetail detail) {
                destroyStudio();
                new AlertDialog.Builder(StudioActivity.this)
                        .setMessage("התצוגה התלת־ממדית נעצרה. אפשר לחזור למטבח במצב חסכוני.")
                        .setPositiveButton("חזרה למטבח", (dialog, which) -> {
                            page = "/index.html?eco=1";
                            startStudio();
                        }).setOnCancelListener(dialog -> finish()).show();
                return true;
            }
        });
        studio.loadUrl(ORIGIN + page);
    }

    private void saveImage(String data) {
        if (pendingPng != null || data == null || data.length() > MAX_BASE64
                || !data.startsWith("iVBORw0KGgo")) {
            notifyUser("לא ניתן לשמור את התמונה. נסו רזולוציה נמוכה יותר.");
            return;
        }
        pendingPng = data;
        Intent intent = new Intent(Intent.ACTION_CREATE_DOCUMENT)
                .addCategory(Intent.CATEGORY_OPENABLE).setType("image/png")
                .putExtra(Intent.EXTRA_TITLE, "KitchenSim-" + System.currentTimeMillis() + ".png");
        try { startActivityForResult(intent, SAVE); }
        catch (android.content.ActivityNotFoundException ex) {
            pendingPng = null;
            notifyUser("לא נמצא יישום לשמירת קבצים");
        }
    }

    @Override protected void onActivityResult(int request, int result, Intent response) {
        super.onActivityResult(request, result, response);
        if (request != SAVE) return;
        String data = pendingPng;
        pendingPng = null;
        if (result != RESULT_OK || response == null || response.getData() == null) return;
        if (data == null) { notifyUser("יש לצלם את התמונה מחדש"); return; }
        Uri target = response.getData();
        files.execute(() -> {
            try {
                try (OutputStream stream = getContentResolver().openOutputStream(target)) {
                    if (stream == null) throw new IOException();
                    stream.write(Base64.decode(data, Base64.NO_WRAP));
                }
                notifyUser("התמונה נשמרה");
            } catch (IOException | RuntimeException error) { notifyUser("שמירת התמונה נכשלה"); }
        });
    }

    private void notifyUser(String text) {
        runOnUiThread(() -> Toast.makeText(this, text, Toast.LENGTH_SHORT).show());
    }

    private void back() {
        WebView current = studio;
        if (current == null) { finish(); return; }
        current.evaluateJavascript("window.studioBack?.() === true", consumed -> {
            if (current != studio || "true".equals(consumed)) return;
            if (page.equals("/tour.html")) current.loadUrl(ORIGIN + "/index.html");
            else finish();
        });
    }

    @Override public void onBackPressed() { back(); }
    @Override protected void onResume() { super.onResume(); if (studio != null) studio.onResume(); }
    @Override protected void onPause() { if (studio != null) studio.onPause(); super.onPause(); }
    private void destroyStudio() {
        if (port != null) { port.close(); port = null; }
        if (studio != null) { frame.removeView(studio); studio.destroy(); studio = null; }
    }
    @Override protected void onDestroy() { destroyStudio(); files.shutdown(); super.onDestroy(); }
}
