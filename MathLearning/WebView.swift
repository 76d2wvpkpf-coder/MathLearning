import SwiftUI
import WebKit

/// Mostra a aplicação incluída na pasta `web` (funciona sem internet).
private func makeWebView() -> WKWebView {
    let configuration = WKWebViewConfiguration()
    unlockFrameRate(configuration.preferences)
    let view = WKWebView(frame: .zero, configuration: configuration)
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
