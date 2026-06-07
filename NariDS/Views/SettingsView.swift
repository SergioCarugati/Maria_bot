import SwiftUI

struct SettingsView: View {
    @EnvironmentObject var state: EmulatorState
    @Environment(\.dismiss) var dismiss
    @ObservedObject var settings: AppSettings

    init() {
        // Settings initialized from environment
        settings = AppSettings()
    }

    var body: some View {
        NavigationView {
            ZStack {
                Color(white: 0.06).ignoresSafeArea()
                Form {

                    // MARK: Screen
                    Section {
                        // Screen scale slider
                        VStack(alignment: .leading, spacing: 8) {
                            HStack {
                                Text("Top Screen Size")
                                    .foregroundColor(.white)
                                Spacer()
                                Text(String(format: "%.0f%%", state.settings.topScreenScale * 100))
                                    .foregroundColor(.gray)
                                    .font(.caption)
                            }
                            Slider(value: $state.settings.topScreenScale, in: 0.6...2.0, step: 0.05)
                                .tint(.blue)
                                .onChange(of: state.settings.topScreenScale) { _ in state.settings.saveToDisk() }
                            HStack {
                                Text("Smaller").font(.caption2).foregroundColor(.gray)
                                Spacer()
                                Text("Larger").font(.caption2).foregroundColor(.gray)
                            }
                        }

                        VStack(alignment: .leading, spacing: 8) {
                            HStack {
                                Text("Screen Gap")
                                    .foregroundColor(.white)
                                Spacer()
                                Text("\(Int(state.settings.screenGap))px")
                                    .foregroundColor(.gray).font(.caption)
                            }
                            Slider(value: $state.settings.screenGap, in: 0...24, step: 1)
                                .tint(.blue)
                                .onChange(of: state.settings.screenGap) { _ in state.settings.saveToDisk() }
                        }

                        Picker("Screen Filter", selection: $state.settings.screenFilter) {
                            ForEach(AppSettings.ScreenFilter.allCases, id: \.self) { f in
                                Text(f.rawValue).tag(f)
                            }
                        }
                        .foregroundColor(.white)
                        .onChange(of: state.settings.screenFilter) { _ in state.settings.saveToDisk() }

                        Toggle("Show FPS Counter", isOn: $state.settings.showFPS)
                            .foregroundColor(.white)
                            .toggleStyle(SwitchToggleStyle(tint: .blue))
                            .onChange(of: state.settings.showFPS) { _ in state.settings.saveToDisk() }

                        Toggle("Touch Screen Indicator", isOn: $state.settings.showTouchIndicator)
                            .foregroundColor(.white)
                            .toggleStyle(SwitchToggleStyle(tint: .blue))
                    } header: {
                        Text("DISPLAY").foregroundColor(.gray).font(.caption)
                    }
                    .listRowBackground(Color(white: 0.14))

                    // MARK: Controls
                    Section {
                        VStack(alignment: .leading, spacing: 8) {
                            HStack {
                                Text("Control Opacity")
                                    .foregroundColor(.white)
                                Spacer()
                                Text(String(format: "%.0f%%", state.settings.controlOpacity * 100))
                                    .foregroundColor(.gray).font(.caption)
                            }
                            Slider(value: $state.settings.controlOpacity, in: 0.2...1.0, step: 0.05)
                                .tint(.blue)
                                .onChange(of: state.settings.controlOpacity) { _ in state.settings.saveToDisk() }
                        }

                        VStack(alignment: .leading, spacing: 8) {
                            HStack {
                                Text("Control Size")
                                    .foregroundColor(.white)
                                Spacer()
                                Text(String(format: "%.0f%%", state.settings.controlScale * 100))
                                    .foregroundColor(.gray).font(.caption)
                            }
                            Slider(value: $state.settings.controlScale, in: 0.7...1.3, step: 0.05)
                                .tint(.blue)
                                .onChange(of: state.settings.controlScale) { _ in state.settings.saveToDisk() }
                        }

                        Toggle("Haptic Feedback", isOn: $state.settings.hapticFeedback)
                            .foregroundColor(.white)
                            .toggleStyle(SwitchToggleStyle(tint: .blue))
                            .onChange(of: state.settings.hapticFeedback) { _ in state.settings.saveToDisk() }
                    } header: {
                        Text("CONTROLS").foregroundColor(.gray).font(.caption)
                    }
                    .listRowBackground(Color(white: 0.14))

                    // MARK: Audio
                    Section {
                        Toggle("Enable Sound", isOn: $state.settings.soundEnabled)
                            .foregroundColor(.white)
                            .toggleStyle(SwitchToggleStyle(tint: .blue))
                            .onChange(of: state.settings.soundEnabled) { val in
                                state.emulator.soundEnabled = val
                                state.settings.saveToDisk()
                            }

                        VStack(alignment: .leading, spacing: 8) {
                            HStack {
                                Text("Volume")
                                    .foregroundColor(.white)
                                Spacer()
                                Text(String(format: "%.0f%%", state.settings.volume * 100))
                                    .foregroundColor(.gray).font(.caption)
                            }
                            Slider(value: $state.settings.volume, in: 0...1, step: 0.05)
                                .tint(.blue)
                                .onChange(of: state.settings.volume) { _ in state.settings.saveToDisk() }
                        }

                        Picker("Audio Latency", selection: $state.settings.audioLatency) {
                            ForEach(AppSettings.AudioLatency.allCases, id: \.self) { l in
                                Text(l.rawValue).tag(l)
                            }
                        }
                        .foregroundColor(.white)
                    } header: {
                        Text("AUDIO").foregroundColor(.gray).font(.caption)
                    }
                    .listRowBackground(Color(white: 0.14))

                    // MARK: Performance
                    Section {
                        Toggle("Speed Limit (60 FPS)", isOn: $state.settings.speedLimit)
                            .foregroundColor(.white)
                            .toggleStyle(SwitchToggleStyle(tint: .blue))
                            .onChange(of: state.settings.speedLimit) { _ in state.settings.saveToDisk() }

                        Stepper(
                            "Frame Skip: \(state.settings.skipFrames)",
                            value: $state.settings.skipFrames, in: 0...4
                        )
                        .foregroundColor(.white)
                        .onChange(of: state.settings.skipFrames) { _ in state.settings.saveToDisk() }
                    } header: {
                        Text("PERFORMANCE").foregroundColor(.gray).font(.caption)
                    }
                    .listRowBackground(Color(white: 0.14))

                    // MARK: Auto Save
                    Section {
                        Toggle("Auto Save", isOn: $state.settings.autoSave)
                            .foregroundColor(.white)
                            .toggleStyle(SwitchToggleStyle(tint: .blue))
                            .onChange(of: state.settings.autoSave) { _ in state.settings.saveToDisk() }

                        if state.settings.autoSave {
                            Picker("Interval", selection: $state.settings.autoSaveInterval) {
                                Text("1 min").tag(TimeInterval(60))
                                Text("5 min").tag(TimeInterval(300))
                                Text("10 min").tag(TimeInterval(600))
                                Text("15 min").tag(TimeInterval(900))
                            }
                            .foregroundColor(.white)
                        }
                    } header: {
                        Text("AUTO SAVE").foregroundColor(.gray).font(.caption)
                    }
                    .listRowBackground(Color(white: 0.14))

                    // MARK: About
                    Section {
                        HStack {
                            Text("NariDS Emulator")
                                .foregroundColor(.white)
                            Spacer()
                            Text("v1.0")
                                .foregroundColor(.gray)
                                .font(.caption)
                        }
                        HStack {
                            Text("Core")
                                .foregroundColor(.white)
                            Spacer()
                            Text("Custom ARM")
                                .foregroundColor(.gray)
                                .font(.caption)
                        }
                    } header: {
                        Text("ABOUT").foregroundColor(.gray).font(.caption)
                    }
                    .listRowBackground(Color(white: 0.14))
                }
                .scrollContentBackground(.hidden)
            }
            .navigationTitle("Settings")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .navigationBarLeading) {
                    Button("Done") { dismiss() }.foregroundColor(.white)
                }
            }
        }
    }
}
