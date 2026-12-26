import SwiftUI
import WebKit

/// Mostra a aplicação incluída na pasta `web` (funciona sem internet).
private func makeWebView() -> WKWebView {
    let view = WKWebView(frame: .zero, configuration: WKWebViewConfiguration())
    if let index = Bundle.main.url(forResource: "index", withExtension: "html", subdirectory: "web") {
        view.loadFileURL(index, allowingReadAccessTo: index.deletingLastPathComponent())
    }
    return view
}

#if os(macOS)
struct WebView: NSViewRepresentable {
    func makeNSView(context: Context) -> WKWebView { makeWebView() }
    func updateNSView(_ view: WKWebView, context: Context) {}
}
#else
struct WebView: UIViewRepresentable {
    func makeUIView(context: Context) -> WKWebView { makeWebView() }
    func updateUIView(_ view: WKWebView, context: Context) {}
}
#endif
