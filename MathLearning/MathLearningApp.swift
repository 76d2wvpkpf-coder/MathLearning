import SwiftUI

@main
struct MathLearningApp: App {
    var body: some Scene {
        WindowGroup {
            WebView()
                #if os(macOS)
                .ignoresSafeArea(edges: .bottom)
                .frame(minWidth: 420, minHeight: 600)
                #else
                // no iPhone e no iPad a página ocupa o ecrã todo e respeita ela as margens seguras
                .ignoresSafeArea()
                #endif
        }
        #if os(macOS)
        .defaultSize(width: 1180, height: 820)
        #endif
    }
}
