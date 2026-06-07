import SwiftUI
import UIKit

// MARK: - Full Control Pad

struct ControlPadView: View {
    @EnvironmentObject var state: EmulatorState

    var body: some View {
        HStack(alignment: .center, spacing: 0) {
            DpadAreaView()
                .frame(maxWidth: .infinity)

            // Center buttons
            VStack(spacing: 8) {
                HStack(spacing: 12) {
                    CenterButton(label: "SELECT", button: NDSButton.select)
                    CenterButton(label: "START", button: NDSButton.start)
                }
                HStack(spacing: 16) {
                    ShoulderButton(label: "L", button: NDSButton.l, leading: true)
                    ShoulderButton(label: "R", button: NDSButton.r, leading: false)
                }
            }
            .frame(maxWidth: .infinity)

            ButtonAreaView()
                .frame(maxWidth: .infinity)
        }
        .padding(.vertical, 8)
        .opacity(state.settings.controlOpacity)
        .scaleEffect(state.settings.controlScale)
    }
}

// MARK: - D-Pad

struct DpadAreaView: View {
    @EnvironmentObject var state: EmulatorState

    var body: some View {
        VStack(spacing: 0) {
            DPad()
            Spacer().frame(height: 8)
        }
    }
}

struct DPad: View {
    @EnvironmentObject var state: EmulatorState
    @State private var activeDirections: Set<NDSButton> = []
    let size: CGFloat = 110

    var body: some View {
        ZStack {
            // Base circle
            Circle()
                .fill(Color(white: 0.15))
                .frame(width: size, height: size)

            // Cross arms
            VStack(spacing: 0) {
                Spacer()
                DPadArm(direction: NDSButton.up, systemImage: "chevron.up")
                HStack(spacing: 0) {
                    DPadArm(direction: NDSButton.left, systemImage: "chevron.left")
                    Rectangle().fill(Color(white: 0.2)).frame(width: 34, height: 34)
                    DPadArm(direction: NDSButton.right, systemImage: "chevron.right")
                }
                DPadArm(direction: NDSButton.down, systemImage: "chevron.down")
                Spacer()
            }
        }
        .frame(width: size, height: size)
        .gesture(
            DragGesture(minimumDistance: 0, coordinateSpace: .local)
                .onChanged { value in
                    updateDirections(from: value.location, size: size)
                }
                .onEnded { _ in
                    for dir in activeDirections { state.releaseButton(dir) }
                    activeDirections.removeAll()
                }
        )
    }

    private func updateDirections(from point: CGPoint, size: CGFloat) {
        let center = CGPoint(x: size/2, y: size/2)
        let dx = point.x - center.x
        let dy = point.y - center.y
        let threshold: CGFloat = 12

        var newDirs: Set<NDSButton> = []
        if dy < -threshold { newDirs.insert(.up) }
        if dy >  threshold { newDirs.insert(.down) }
        if dx < -threshold { newDirs.insert(.left) }
        if dx >  threshold { newDirs.insert(.right) }

        // Release old, press new
        for dir in activeDirections where !newDirs.contains(dir) {
            state.releaseButton(dir)
        }
        for dir in newDirs where !activeDirections.contains(dir) {
            state.pressButton(dir)
            if state.settings.hapticFeedback { haptic() }
        }
        activeDirections = newDirs
    }

    private func haptic() {
        let gen = UIImpactFeedbackGenerator(style: .light)
        gen.impactOccurred(intensity: 0.5)
    }
}

struct DPadArm: View {
    let direction: NDSButton
    let systemImage: String

    var body: some View {
        Image(systemName: systemImage)
            .font(.system(size: 14, weight: .bold))
            .foregroundColor(.white.opacity(0.6))
            .frame(width: 34, height: 34)
            .background(Color(white: 0.2))
    }
}

// MARK: - Button Area (A/B/X/Y)

struct ButtonAreaView: View {
    @EnvironmentObject var state: EmulatorState

    var body: some View {
        VStack(spacing: 0) {
            ZStack {
                // X
                GameButton(label: "X", button: NDSButton.x, color: .init(hex: "#5B7FD4"))
                    .offset(y: -38)
                // Y
                GameButton(label: "Y", button: NDSButton.y, color: .init(hex: "#C8A800"))
                    .offset(x: -38)
                // A
                GameButton(label: "A", button: NDSButton.a, color: .init(hex: "#D4443C"))
                    .offset(x: 38)
                // B
                GameButton(label: "B", button: NDSButton.b, color: .init(hex: "#3FAF3F"))
                    .offset(y: 38)
            }
            .frame(width: 110, height: 110)
        }
    }
}

struct GameButton: View {
    @EnvironmentObject var state: EmulatorState
    let label: String
    let button: NDSButton
    let color: Color
    @State private var isPressed = false
    let size: CGFloat = 36

    var body: some View {
        Button(action: {}) {
            ZStack {
                Circle()
                    .fill(isPressed ? color.opacity(0.9) : Color(white: 0.18))
                    .frame(width: size, height: size)
                    .shadow(color: color.opacity(0.4), radius: isPressed ? 2 : 6, y: isPressed ? 0 : 3)
                Circle()
                    .stroke(color.opacity(0.5), lineWidth: 1.5)
                    .frame(width: size, height: size)
                Text(label)
                    .font(.system(size: 13, weight: .bold))
                    .foregroundColor(isPressed ? .white : color)
            }
        }
        .buttonStyle(.plain)
        ._onButtonGesture(pressing: { pressing in
            withAnimation(.easeInOut(duration: 0.06)) { isPressed = pressing }
            if pressing {
                state.pressButton(button)
                if state.settings.hapticFeedback {
                    UIImpactFeedbackGenerator(style: .medium).impactOccurred()
                }
            } else {
                state.releaseButton(button)
            }
        }, perform: {})
    }
}

// MARK: - Shoulder Buttons

struct ShoulderButton: View {
    @EnvironmentObject var state: EmulatorState
    let label: String
    let button: NDSButton
    let leading: Bool
    @State private var isPressed = false

    var body: some View {
        Button(action: {}) {
            Text(label)
                .font(.system(size: 13, weight: .heavy))
                .foregroundColor(isPressed ? .white : .gray)
                .frame(width: 44, height: 22)
                .background(
                    RoundedRectangle(cornerRadius: leading ? 10 : 10)
                        .fill(isPressed ? Color.blue : Color(white: 0.2))
                        .shadow(color: .blue.opacity(isPressed ? 0.4 : 0), radius: 4)
                )
        }
        .buttonStyle(.plain)
        ._onButtonGesture(pressing: { pressing in
            withAnimation(.easeInOut(duration: 0.06)) { isPressed = pressing }
            if pressing {
                state.pressButton(button)
                if state.settings.hapticFeedback {
                    UIImpactFeedbackGenerator(style: .rigid).impactOccurred()
                }
            } else {
                state.releaseButton(button)
            }
        }, perform: {})
    }
}

// MARK: - Center Buttons (Start/Select)

struct CenterButton: View {
    @EnvironmentObject var state: EmulatorState
    let label: String
    let button: NDSButton
    @State private var isPressed = false

    var body: some View {
        Button(action: {}) {
            Text(label)
                .font(.system(size: 8, weight: .bold))
                .tracking(0.5)
                .foregroundColor(isPressed ? .white : .gray)
                .frame(width: 44, height: 16)
                .background(
                    Capsule()
                        .fill(isPressed ? Color.white.opacity(0.3) : Color(white: 0.2))
                )
        }
        .buttonStyle(.plain)
        ._onButtonGesture(pressing: { pressing in
            withAnimation(.easeInOut(duration: 0.06)) { isPressed = pressing }
            if pressing { state.pressButton(button) } else { state.releaseButton(button) }
        }, perform: {})
    }
}

// MARK: - Helpers

extension Color {
    init(hex: String) {
        let hex = hex.trimmingCharacters(in: CharacterSet.alphanumerics.inverted)
        var int: UInt64 = 0
        Scanner(string: hex).scanHexInt64(&int)
        let r = Double((int >> 16) & 0xFF) / 255
        let g = Double((int >> 8) & 0xFF) / 255
        let b = Double(int & 0xFF) / 255
        self.init(red: r, green: g, blue: b)
    }
}

// SwiftUI _onButtonGesture extension for proper button press/release
extension View {
    func _onButtonGesture(pressing: @escaping (Bool) -> Void, perform: @escaping () -> Void) -> some View {
        self.simultaneousGesture(
            DragGesture(minimumDistance: 0)
                .onChanged { _ in pressing(true) }
                .onEnded { _ in pressing(false); perform() }
        )
    }
}
