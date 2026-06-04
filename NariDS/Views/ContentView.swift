import SwiftUI

struct ContentView: View {
    @EnvironmentObject var state: EmulatorState
    @State private var showLibrary = true

    var body: some View {
        Group {
            if state.isRunning {
                EmulatorView()
            } else {
                LibraryView()
            }
        }
        .preferredColorScheme(.dark)
        .statusBar(hidden: !state.settings.showStatusBar)
    }
}
