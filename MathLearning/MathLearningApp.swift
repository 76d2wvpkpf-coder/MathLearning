import SwiftUI

@main
struct MathLearningApp: App {
    var body: some Scene {
        WindowGroup {
            WebView()
                .ignoresSafeArea(edges: .bottom)
                #if os(macOS)
                .frame(minWidth: 420, minHeight: 600)
                #endif
        }
        #if os(macOS)
        .defaultSize(width: 1180, height: 820)
        #endif
    }
}
