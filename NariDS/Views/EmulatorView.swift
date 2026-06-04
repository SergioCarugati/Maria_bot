import SwiftUI
import UIKit

struct EmulatorView: View {
    @EnvironmentObject var state: EmulatorState
    @State private var showMenu = false
    @State private var showSaveStates = false
    @State private var showCheats = false
    @State private var showSettings = false
    @State private var isLandscape = false
    @State private var menuTimer: Timer?
    @State private var fastForwardActive = false

    var body: some View {
        GeometryReader { geo in
            ZStack {
                Color.black.ignoresSafeArea()

                // Main layout
                if geo.size.width > geo.size.height {
                    LandscapeLayout(geometry: geo)
                } else {
                    PortraitLayout(geometry: geo)
                }

                // Overlay menu button (tap top center to open)
                VStack {
                    HStack {
                        Spacer()
                        Button { showMenu = true } label: {
                            Image(systemName: "ellipsis.circle.fill")
                                .font(.system(size: 22))
                                .foregroundColor(.white.opacity(0.5))
                        }
                        .padding(.top, geo.safeAreaInsets.top + 8)
                        .padding(.trailing, 16)
                    }
                    Spacer()
                }

                // FPS counter
                if state.settings.showFPS {
                    VStack {
                        HStack {
                            Text(String(format: "%.0f FPS", state.fps))
                                .font(.system(size: 11, design: .monospaced))
                                .foregroundColor(.green.opacity(0.8))
                                .padding(6)
                                .background(Color.black.opacity(0.5))
                                .cornerRadius(6)
                                .padding(.leading, 12)
                                .padding(.top, geo.safeAreaInsets.top + 8)
                            Spacer()
                        }
                        Spacer()
                    }
                }

                // Pause overlay
                if state.isPaused {
                    PauseOverlayView()
                }
            }
        }
        .ignoresSafeArea()
        .persistentSystemOverlays(.hidden)
        .sheet(isPresented: $showMenu) {
            GameMenuView(
                onResume: { showMenu = false },
                onReset: { state.resetGame(); showMenu = false },
                onSaveStates: { showMenu = false; showSaveStates = true },
                onCheats: { showMenu = false; showCheats = true },
                onSettings: { showMenu = false; showSettings = true },
                onExit: { state.stopEmulation(); showMenu = false }
            )
            .environmentObject(state)
        }
        .sheet(isPresented: $showSaveStates) {
            SaveStateView()
                .environmentObject(state)
        }
        .sheet(isPresented: $showCheats) {
            CheatView()
                .environmentObject(state)
        }
        .sheet(isPresented: $showSettings) {
            SettingsView()
                .environmentObject(state)
        }
    }
}

// MARK: - Portrait Layout

struct PortraitLayout: View {
    @EnvironmentObject var state: EmulatorState
    let geometry: GeometryProxy

    var body: some View {
        let availH = geometry.size.height
        let availW = geometry.size.width
        let gap    = state.settings.screenGap
        let scale  = state.settings.topScreenScale  // 1.0 - 2.0

        // Top screen is larger; bottom screen fills rest
        let aspectRatio: CGFloat = 256.0 / 192.0
        let topW = min(availW, availW * scale)
        let topH = topW / aspectRatio
        let botH = min((availW / aspectRatio), availH - topH - gap - 120)
        let botW = botH * aspectRatio

        VStack(spacing: 0) {
            // Top screen (main, larger)
            NDSScreenView(image: state.topScreenImage, isTop: true)
                .frame(width: topW, height: topH)
                .cornerRadius(4)
                .shadow(color: .blue.opacity(0.2), radius: 12, y: 4)

            Spacer().frame(height: gap)

            // Bottom screen (touch, smaller)
            NDSScreenView(image: state.bottomScreenImage, isTop: false)
                .frame(width: botW, height: botH)
                .cornerRadius(4)
                .overlay(
                    // Touch input handler
                    TouchScreenOverlay(screenWidth: botW, screenHeight: botH)
                )

            Spacer()

            // Controls
            ControlPadView()
                .padding(.horizontal, 8)
                .padding(.bottom, geometry.safeAreaInsets.bottom + 8)
        }
        .frame(width: availW, height: availH)
    }
}

// MARK: - Landscape Layout

struct LandscapeLayout: View {
    @EnvironmentObject var state: EmulatorState
    let geometry: GeometryProxy

    var body: some View {
        let h = geometry.size.height
        let safeW = geometry.size.width - geometry.safeAreaInsets.leading - geometry.safeAreaInsets.trailing
        let aspectRatio: CGFloat = 256.0 / 192.0

        let controlW: CGFloat = 140
        let screenArea = safeW - controlW * 2 - 16
        let topH = h * 0.6
        let topW = min(topH * aspectRatio, screenArea * 0.6)
        let botH = h * 0.38
        let botW = botH * aspectRatio

        HStack(spacing: 0) {
            // Left controls
            DpadAreaView()
                .frame(width: controlW)
                .padding(.leading, geometry.safeAreaInsets.leading)

            // Screens stacked in center
            VStack(spacing: state.settings.screenGap) {
                NDSScreenView(image: state.topScreenImage, isTop: true)
                    .frame(width: topW, height: topH)
                    .cornerRadius(4)

                NDSScreenView(image: state.bottomScreenImage, isTop: false)
                    .frame(width: botW, height: botH)
                    .cornerRadius(4)
                    .overlay(
                        TouchScreenOverlay(screenWidth: botW, screenHeight: botH)
                    )
            }
            .frame(maxWidth: .infinity)

            // Right controls
            ButtonAreaView()
                .frame(width: controlW)
                .padding(.trailing, geometry.safeAreaInsets.trailing)
        }
        .frame(width: geometry.size.width, height: h)
    }
}

// MARK: - Screen Views

struct NDSScreenView: View {
    let image: UIImage?
    let isTop: Bool
    @EnvironmentObject var state: EmulatorState

    var body: some View {
        ZStack {
            Rectangle()
                .fill(Color.black)

            if let img = image {
                Image(uiImage: img)
                    .resizable()
                    .interpolation(interpolationMode)
                    .aspectRatio(contentMode: .fill)
            } else {
                // Placeholder
                VStack(spacing: 8) {
                    Image(systemName: "display")
                        .font(.system(size: 28))
                        .foregroundColor(.white.opacity(0.2))
                    Text(isTop ? "Top Screen" : "Touch Screen")
                        .font(.caption2)
                        .foregroundColor(.white.opacity(0.15))
                }
            }
        }
        .overlay(
            // Screen border / bezel effect
            RoundedRectangle(cornerRadius: 4)
                .stroke(Color.white.opacity(0.06), lineWidth: 1)
        )
    }

    var interpolationMode: Image.Interpolation {
        switch state.settings.screenFilter {
        case .nearest: return .none
        case .bilinear, .lcd, .crt: return .medium
        }
    }
}

// MARK: - Touch Screen Overlay

struct TouchScreenOverlay: View {
    @EnvironmentObject var state: EmulatorState
    let screenWidth: CGFloat
    let screenHeight: CGFloat
    @State private var touchIndicatorPos: CGPoint?

    var body: some View {
        ZStack {
            Color.clear
                .contentShape(Rectangle())
                .gesture(
                    DragGesture(minimumDistance: 0, coordinateSpace: .local)
                        .onChanged { value in
                            let x = value.location.x / screenWidth
                            let y = value.location.y / screenHeight
                            let ndsx = UInt16(max(0, min(255, x * 255)))
                            let ndsy = UInt16(max(0, min(191, y * 191)))
                            state.touchAt(x: ndsx, y: ndsy)
                            if state.settings.showTouchIndicator {
                                touchIndicatorPos = value.location
                            }
                        }
                        .onEnded { _ in
                            state.releaseTouch()
                            touchIndicatorPos = nil
                        }
                )

            // Touch indicator
            if let pos = touchIndicatorPos, state.settings.showTouchIndicator {
                Circle()
                    .fill(Color.white.opacity(0.3))
                    .frame(width: 20, height: 20)
                    .position(pos)
                    .allowsHitTesting(false)
            }
        }
    }
}

// MARK: - Pause Overlay

struct PauseOverlayView: View {
    @EnvironmentObject var state: EmulatorState

    var body: some View {
        ZStack {
            Color.black.opacity(0.6).ignoresSafeArea()
            VStack(spacing: 20) {
                Image(systemName: "pause.circle.fill")
                    .font(.system(size: 64))
                    .foregroundColor(.white.opacity(0.8))
                Text("PAUSED")
                    .font(.title2).fontWeight(.heavy)
                    .foregroundColor(.white)
                    .tracking(4)
                Button {
                    state.resumeEmulation()
                } label: {
                    Text("Resume")
                        .font(.headline)
                        .foregroundColor(.black)
                        .padding(.horizontal, 32).padding(.vertical, 14)
                        .background(Color.white)
                        .cornerRadius(12)
                }
            }
        }
        .onTapGesture { state.resumeEmulation() }
    }
}

// MARK: - Game Menu

struct GameMenuView: View {
    @EnvironmentObject var state: EmulatorState
    let onResume: () -> Void
    let onReset: () -> Void
    let onSaveStates: () -> Void
    let onCheats: () -> Void
    let onSettings: () -> Void
    let onExit: () -> Void

    var body: some View {
        NavigationView {
            ZStack {
                Color(white: 0.06).ignoresSafeArea()
                VStack(spacing: 0) {
                    // Game info header
                    if let game = state.currentGame {
                        VStack(spacing: 8) {
                            Image(systemName: "gamecontroller.fill")
                                .font(.system(size: 40))
                                .foregroundColor(.blue)
                            Text(game.displayTitle)
                                .font(.headline)
                                .foregroundColor(.white)
                                .multilineTextAlignment(.center)
                            Text(String(format: "FPS: %.0f", state.fps))
                                .font(.caption)
                                .foregroundColor(.gray)
                        }
                        .padding(.vertical, 24)
                    }

                    Divider().background(Color.white.opacity(0.1))

                    // Menu options
                    List {
                        MenuRow(icon: "play.fill", title: "Resume", color: .green) { onResume() }
                        MenuRow(icon: "arrow.counterclockwise", title: "Reset Game", color: .orange) { onReset() }
                        MenuRow(icon: "square.stack.3d.up.fill", title: "Save States", color: .blue) { onSaveStates() }
                        MenuRow(icon: "star.circle.fill", title: "Cheats", color: .yellow) { onCheats() }
                        MenuRow(icon: "gearshape.fill", title: "Settings", color: .gray) { onSettings() }

                        Divider().background(Color.white.opacity(0.1))

                        MenuRow(icon: "rectangle.portrait.and.arrow.right", title: "Exit to Library", color: .red) { onExit() }
                    }
                    .listStyle(.plain)
                    .scrollContentBackground(.hidden)
                }
            }
            .navigationTitle("Menu")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .navigationBarLeading) {
                    Button("Close") { onResume() }.foregroundColor(.white)
                }
            }
        }
        .onAppear { state.pauseEmulation() }
        .onDisappear { if state.isPaused { state.resumeEmulation() } }
    }
}

struct MenuRow: View {
    let icon: String
    let title: String
    let color: Color
    let action: () -> Void

    var body: some View {
        Button(action: action) {
            HStack(spacing: 14) {
                Image(systemName: icon)
                    .font(.system(size: 16, weight: .semibold))
                    .foregroundColor(color)
                    .frame(width: 28)
                Text(title)
                    .foregroundColor(.white)
                    .font(.body)
                Spacer()
                Image(systemName: "chevron.right")
                    .font(.caption)
                    .foregroundColor(.gray)
            }
            .padding(.vertical, 12)
        }
        .listRowBackground(Color(white: 0.12))
        .listRowSeparatorTint(Color.white.opacity(0.08))
    }
}
