import AVFoundation
import Speech
import SwiftUI
import WebKit

/// Mostra a aplicação incluída na pasta `web` (funciona sem internet).
private func makeWebView() -> WKWebView {
    let configuration = WKWebViewConfiguration()
    unlockFrameRate(configuration.preferences)
    let voice = VoiceBridge()
    configuration.userContentController.add(voice, name: "voz") // o controlador fica com a ponte
    let view = WKWebView(frame: .zero, configuration: configuration)
    voice.view = view
    if let index = Bundle.main.url(forResource: "index", withExtension: "html", subdirectory: "web") {
        view.loadFileURL(index, allowingReadAccessTo: index.deletingLastPathComponent())
    }
    return view
}

/// O WebKit limita as animações a 60 quadros por segundo; assim acompanham o ecrã (120 Hz).
/// Usa uma opção interna do WebKit: se deixar de existir, a app continua a funcionar.
private func unlockFrameRate(_ preferences: WKPreferences) {
    let list = NSSelectorFromString("_features"), set = NSSelectorFromString("_setEnabled:forFeature:")
    let type: AnyObject = WKPreferences.self
    guard type.responds(to: list), preferences.responds(to: set),
          let features = type.perform(list)?.takeUnretainedValue() as? [NSObject],
          let feature = features.first(where: { ($0.value(forKey: "key") as? String) == "PreferPageRenderingUpdatesNear60FPSEnabled" })
    else { return }
    typealias Setter = @convention(c) (AnyObject, Selector, Bool, AnyObject) -> Void
    unsafeBitCast(preferences.method(for: set), to: Setter.self)(preferences, set, false, feature)
}

#if os(macOS)
struct WebView: NSViewRepresentable {
    func makeNSView(context: Context) -> WKWebView { makeWebView() }
    func updateNSView(_ view: WKWebView, context: Context) {}
}
#else
struct WebView: UIViewRepresentable {
    func makeUIView(context: Context) -> WKWebView {
        let view = makeWebView()
        view.scrollView.contentInsetAdjustmentBehavior = .never
        view.allowsBackForwardNavigationGestures = false // deslizar abre os marcadores (gestos.js)
        return view
    }
    func updateUIView(_ view: WKWebView, context: Context) {}
}
#endif

/// Ditar expressões: o reconhecimento de voz do sistema, pedido pela página (web/voz.js).
/// Quando o aparelho o permite, é feito no próprio aparelho, sem enviar o som para fora.
private final class VoiceBridge: NSObject, WKScriptMessageHandler {
    weak var view: WKWebView?
    private let engine = AVAudioEngine()
    private var request: SFSpeechAudioBufferRecognitionRequest?
    private var task: SFSpeechRecognitionTask?
    private var session = 0 // para ignorar respostas de um ditado que já acabou

    func userContentController(_ controller: WKUserContentController, didReceive message: WKScriptMessage) {
        guard let body = message.body as? [String: String] else { return }
        if body["cmd"] == "start" { ask(body["lang"] ?? "pt-PT") } else { stop() }
    }

    private func ask(_ language: String) {
        session += 1
        let current = session
        SFSpeechRecognizer.requestAuthorization { status in
            AVCaptureDevice.requestAccess(for: .audio) { microphone in
                DispatchQueue.main.async {
                    guard current == self.session else { return }
                    guard status == .authorized, microphone else { return self.fail("permissao") }
                    self.listen(language)
                }
            }
        }
    }

    private func listen(_ language: String) {
        task?.cancel()
        silence()
        guard let recognizer = SFSpeechRecognizer(locale: Locale(identifier: language)), recognizer.isAvailable else { return fail("indisponivel") }
        let request = SFSpeechAudioBufferRecognitionRequest()
        request.shouldReportPartialResults = true
        request.taskHint = .dictation
        request.addsPunctuation = false
        request.contextualStrings = ["x ao quadrado", "x ao cubo", "raiz quadrada", "elevado a", "seno", "cosseno", "tangente", "logaritmo", "integral", "derivada", "limite", "somatório"]
        if recognizer.supportsOnDeviceRecognition { request.requiresOnDeviceRecognition = true }
        self.request = request
        do {
            #if os(iOS)
            try AVAudioSession.sharedInstance().setCategory(.record, mode: .measurement, options: .duckOthers)
            try AVAudioSession.sharedInstance().setActive(true, options: .notifyOthersOnDeactivation)
            #endif
            let input = engine.inputNode
            let format = input.outputFormat(forBus: 0)
            guard format.sampleRate > 0, format.channelCount > 0 else { return fail("microfone") }
            input.installTap(onBus: 0, bufferSize: 1024, format: format) { buffer, _ in request.append(buffer) }
            engine.prepare()
            try engine.start()
        } catch {
            silence()
            return fail("microfone")
        }
        let current = session
        task = recognizer.recognitionTask(with: request) { [weak self] result, error in
            DispatchQueue.main.async {
                guard let self, current == self.session else { return }
                if let result {
                    self.call("VOZ.ouvi", result.bestTranscription.formattedString, result.isFinal)
                    if result.isFinal { self.silence() }
                } else if error != nil {
                    self.silence()
                    self.call("VOZ.erro", "", true)
                }
            }
        }
    }

    /// Deixa de gravar; o resultado final ainda chega.
    private func stop() {
        if task == nil { session += 1 } // ainda à espera das permissões
        silence()
    }

    private func silence() {
        guard request != nil else { return } // nunca se gravou: não se toca no microfone
        if engine.isRunning { engine.stop() }
        engine.inputNode.removeTap(onBus: 0)
        request?.endAudio()
        request = nil
        #if os(iOS)
        try? AVAudioSession.sharedInstance().setActive(false, options: .notifyOthersOnDeactivation)
        // volta a deixar ouvir: depois de ditar, o botão «Falar» tem de se ouvir pelo altifalante
        try? AVAudioSession.sharedInstance().setCategory(.playback, mode: .spokenAudio, options: .duckOthers)
        #endif
    }

    private func fail(_ reason: String) { call("VOZ.erro", reason, true) }

    private func call(_ function: String, _ text: String, _ final: Bool) {
        guard let data = try? JSONSerialization.data(withJSONObject: [text]), let list = String(data: data, encoding: .utf8) else { return }
        view?.evaluateJavaScript("\(function)(\(list)[0], \(final))")
    }
}
