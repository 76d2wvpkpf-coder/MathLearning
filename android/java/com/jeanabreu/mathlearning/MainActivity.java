package com.jeanabreu.mathlearning;

import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.media.AudioAttributes;
import android.net.Uri;
import android.os.Bundle;
import android.speech.RecognitionListener;
import android.speech.RecognizerIntent;
import android.speech.SpeechRecognizer;
import android.speech.tts.TextToSpeech;
import android.speech.tts.UtteranceProgressListener;
import android.speech.tts.Voice;
import android.webkit.JavascriptInterface;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

import org.json.JSONArray;
import org.json.JSONObject;

import java.util.ArrayList;
import java.util.Locale;

/** Mostra a aplicação incluída na pasta `web` (funciona sem internet), como a versão da Apple. */
public class MainActivity extends Activity {
    private static final String HOME = "file:///android_asset/web/index.html";

    private WebView web;
    private TextToSpeech speech;
    private boolean speechReady;
    private int utterance;
    private SpeechRecognizer recognizer;
    private String waitingLanguage;  // ditado à espera da autorização do microfone

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        web = new WebView(this);
        WebSettings settings = web.getSettings();
        settings.setJavaScriptEnabled(true);
        settings.setDomStorageEnabled(true);    // histórico, pontuações, preferências
        settings.setAllowFileAccess(true);
        settings.setTextZoom(100);              // o desenho já se adapta ao ecrã
        web.addJavascriptInterface(new Bridge(), "Android");
        web.setWebViewClient(new WebViewClient() {
            @Override
            @SuppressWarnings("deprecation")
            public boolean shouldOverrideUrlLoading(WebView view, String url) {
                if (url.startsWith("file:///android_asset/")) return false;
                if (url.startsWith("https://")) startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(url)));
                return true;  // a ponte nativa só serve as páginas da própria app
            }
        });
        setContentView(web);
        if (state == null || web.restoreState(state) == null) web.loadUrl(HOME);

        speech = new TextToSpeech(this, new TextToSpeech.OnInitListener() {
            @Override
            public void onInit(int status) {
                speechReady = status == TextToSpeech.SUCCESS;
                if (!speechReady) return;
                speech.setAudioAttributes(new AudioAttributes.Builder()
                        .setUsage(AudioAttributes.USAGE_ASSISTANCE_ACCESSIBILITY)
                        .setContentType(AudioAttributes.CONTENT_TYPE_SPEECH).build());
                speech.setOnUtteranceProgressListener(new UtteranceProgressListener() {
                    @Override public void onStart(String id) { }
                    @Override public void onDone(String id) { finished(id); }
                    @Override public void onError(String id) { finished(id); }
                });
            }
        });
    }

    @Override
    protected void onSaveInstanceState(Bundle state) {
        super.onSaveInstanceState(state);
        web.saveState(state);
    }

    /** O botão «voltar»: fecha o menu, depois volta à página anterior, e só então sai. */
    @Override
    public void onBackPressed() {
        web.evaluateJavascript("(function(){var n=document.getElementById('nav');"
                + "if(n&&n.classList.contains('open')){document.getElementById('menuBtn').click();return true}return false})()",
                new android.webkit.ValueCallback<String>() {
                    @Override
                    public void onReceiveValue(String closed) {
                        if ("true".equals(closed)) return;
                        if (web.canGoBack()) web.goBack();
                        else MainActivity.super.onBackPressed();
                    }
                });
    }

    @Override
    protected void onPause() {
        super.onPause();
        if (speech != null) speech.stop();
        stopListening();
        js("window.FALA&&FALA.acabou&&FALA.acabou()");
    }

    @Override
    protected void onDestroy() {
        if (speech != null) speech.shutdown();
        if (recognizer != null) recognizer.destroy();
        web.destroy();
        super.onDestroy();
    }

    private void js(final String code) {
        runOnUiThread(new Runnable() {
            @Override
            public void run() { web.evaluateJavascript(code, null); }
        });
    }

    /* ---------- o que a página pede ao sistema ---------- */
    private class Bridge {
        @JavascriptInterface
        public void post(final String name, final String message) {
            runOnUiThread(new Runnable() {
                @Override
                public void run() {
                    try {
                        JSONObject body = new JSONObject(message);
                        String cmd = body.optString("cmd");
                        String lang = body.optString("lang", "pt-PT");
                        if (name.equals("fala")) {
                            if (cmd.equals("say")) say(body.optString("text"), lang);
                            else { utterance++; if (speech != null) speech.stop(); }
                        } else if (name.equals("voz")) {
                            if (cmd.equals("start")) listen(lang);
                            else if (recognizer != null) recognizer.stopListening();
                        }
                    } catch (Exception e) {
                        js("window.VOZ&&VOZ.erro('indisponivel')");
                    }
                }
            });
        }
    }

    /* ---------- ler em voz alta ---------- */
    private void say(String text, String language) {
        if (!speechReady || text.isEmpty()) { js("FALA.acabou()"); return; }
        Locale locale = Locale.forLanguageTag(language);
        speech.setLanguage(locale);
        Voice best = null;  // a melhor voz do idioma que funcione sem internet
        try {
            for (Voice voice : speech.getVoices()) {
                if (!voice.getLocale().getLanguage().equals(locale.getLanguage())
                        || !voice.getLocale().getCountry().equals(locale.getCountry())
                        || voice.isNetworkConnectionRequired()
                        || voice.getFeatures().contains(TextToSpeech.Engine.KEY_FEATURE_NOT_INSTALLED)) continue;
                if (best == null || voice.getQuality() > best.getQuality()) best = voice;
            }
        } catch (Exception e) { best = null; }
        if (best != null) speech.setVoice(best);
        speech.setSpeechRate(0.95f);
        utterance++;
        // o Android limita o tamanho de cada pedido: vai por frases
        int max = TextToSpeech.getMaxSpeechInputLength() - 1;
        ArrayList<String> parts = new ArrayList<String>();
        while (text.length() > max) {
            int cut = text.lastIndexOf(". ", max);
            if (cut < max / 2) cut = text.lastIndexOf(' ', max);
            if (cut <= 0) cut = max - 1;
            parts.add(text.substring(0, cut + 1));
            text = text.substring(cut + 1);
        }
        parts.add(text);
        for (int i = 0; i < parts.size(); i++) {
            String id = utterance + (i == parts.size() - 1 ? ":fim" : ":" + i);
            speech.speak(parts.get(i), i == 0 ? TextToSpeech.QUEUE_FLUSH : TextToSpeech.QUEUE_ADD, null, id);
        }
    }

    private void finished(final String id) {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (id.equals(utterance + ":fim")) js("FALA.acabou()");
            }
        });
    }

    /* ---------- ditar ---------- */
    private void listen(String language) {
        if (checkSelfPermission(Manifest.permission.RECORD_AUDIO) != PackageManager.PERMISSION_GRANTED) {
            waitingLanguage = language;
            requestPermissions(new String[] {Manifest.permission.RECORD_AUDIO}, 1);
            return;
        }
        if (!SpeechRecognizer.isRecognitionAvailable(this)) { js("VOZ.erro('indisponivel')"); return; }
        if (recognizer != null) recognizer.destroy();
        recognizer = SpeechRecognizer.createSpeechRecognizer(this);
        recognizer.setRecognitionListener(new RecognitionListener() {
            @Override public void onReadyForSpeech(Bundle params) { }
            @Override public void onBeginningOfSpeech() { }
            @Override public void onRmsChanged(float level) { }
            @Override public void onBufferReceived(byte[] buffer) { }
            @Override public void onEndOfSpeech() { }
            @Override public void onEvent(int type, Bundle params) { }
            @Override public void onPartialResults(Bundle results) { heard(results, false); }
            @Override public void onResults(Bundle results) { heard(results, true); }
            @Override public void onError(int error) {
                js("VOZ.erro('" + (error == SpeechRecognizer.ERROR_INSUFFICIENT_PERMISSIONS ? "permissao" : "") + "')");
            }
        });
        Intent intent = new Intent(RecognizerIntent.ACTION_RECOGNIZE_SPEECH);
        intent.putExtra(RecognizerIntent.EXTRA_LANGUAGE_MODEL, RecognizerIntent.LANGUAGE_MODEL_FREE_FORM);
        intent.putExtra(RecognizerIntent.EXTRA_LANGUAGE, language);
        intent.putExtra(RecognizerIntent.EXTRA_PARTIAL_RESULTS, true);
        recognizer.startListening(intent);
    }

    private void stopListening() {
        waitingLanguage = null;
        if (recognizer != null) recognizer.cancel();
    }

    private void heard(Bundle results, boolean last) {
        ArrayList<String> texts = results.getStringArrayList(SpeechRecognizer.RESULTS_RECOGNITION);
        String text = texts == null || texts.isEmpty() ? "" : texts.get(0);
        js("VOZ.ouvi(" + new JSONArray().put(text) + "[0]," + last + ")");
    }

    @Override
    public void onRequestPermissionsResult(int code, String[] permissions, int[] results) {
        if (results.length > 0 && results[0] == PackageManager.PERMISSION_GRANTED && waitingLanguage != null) listen(waitingLanguage);
        else js("VOZ.erro('permissao')");
        waitingLanguage = null;
    }
}
