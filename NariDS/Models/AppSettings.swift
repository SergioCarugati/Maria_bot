import SwiftUI
import Combine

class AppSettings: ObservableObject, Codable {
    // Screen layout
    @Published var screenLayout: ScreenLayout = .portrait
    @Published var topScreenScale: CGFloat = 1.3   // Top screen larger by default
    @Published var screenGap: CGFloat = 4
    @Published var screenFilter: ScreenFilter = .bilinear
    @Published var showTouchIndicator: Bool = true

    // Controls
    @Published var controlOpacity: CGFloat = 0.75
    @Published var controlLayout: ControlLayout = .classic
    @Published var hapticFeedback: Bool = true
    @Published var controlScale: CGFloat = 1.0

    // Audio
    @Published var soundEnabled: Bool = true
    @Published var volume: Float = 0.8
    @Published var audioLatency: AudioLatency = .medium

    // Performance
    @Published var speedLimit: Bool = true
    @Published var skipFrames: Int = 0
    @Published var threaded: Bool = true

    // Display
    @Published var orientation: DeviceOrientation = .auto
    @Published var brightness: CGFloat = 1.0
    @Published var colorCorrection: Bool = false
    @Published var showFPS: Bool = false
    @Published var showStatusBar: Bool = false

    // Theme
    @Published var accentColor: Color = .blue
    @Published var backgroundColor: Color = Color(white: 0.05)

    // Auto-save
    @Published var autoSave: Bool = true
    @Published var autoSaveInterval: TimeInterval = 300  // 5 min

    enum ScreenLayout: String, CaseIterable, Codable {
        case portrait = "Portrait"
        case landscape = "Landscape"
        case single = "Single Screen"
        case sideBy = "Side by Side"

        var displayName: String { rawValue }
    }

    enum ScreenFilter: String, CaseIterable, Codable {
        case nearest = "Nearest Neighbor"
        case bilinear = "Bilinear"
        case lcd = "LCD Effect"
        case crt = "CRT Effect"
    }

    enum ControlLayout: String, CaseIterable, Codable {
        case classic = "Classic"
        case compact = "Compact"
        case split = "Split"
        case custom = "Custom"
    }

    enum AudioLatency: String, CaseIterable, Codable {
        case low = "Low"
        case medium = "Medium"
        case high = "High"
    }

    enum DeviceOrientation: String, CaseIterable, Codable {
        case auto = "Auto"
        case portrait = "Portrait"
        case landscape = "Landscape"
    }

    // MARK: - Persistence

    enum CodingKeys: String, CodingKey {
        case screenLayout, topScreenScale, screenGap, screenFilter
        case showTouchIndicator, controlOpacity, controlLayout
        case hapticFeedback, controlScale, soundEnabled, volume
        case audioLatency, speedLimit, skipFrames, threaded
        case orientation, brightness, colorCorrection, showFPS
        case showStatusBar, autoSave, autoSaveInterval
    }

    init() {
        loadFromDisk()
    }

    required init(from decoder: Decoder) throws {
        let c = try decoder.container(keyedBy: CodingKeys.self)
        screenLayout     = try c.decodeIfPresent(ScreenLayout.self,   forKey: .screenLayout) ?? .portrait
        topScreenScale   = try c.decodeIfPresent(CGFloat.self,        forKey: .topScreenScale) ?? 1.3
        screenGap        = try c.decodeIfPresent(CGFloat.self,        forKey: .screenGap) ?? 4
        screenFilter     = try c.decodeIfPresent(ScreenFilter.self,   forKey: .screenFilter) ?? .bilinear
        showTouchIndicator = try c.decodeIfPresent(Bool.self,         forKey: .showTouchIndicator) ?? true
        controlOpacity   = try c.decodeIfPresent(CGFloat.self,        forKey: .controlOpacity) ?? 0.75
        controlLayout    = try c.decodeIfPresent(ControlLayout.self,  forKey: .controlLayout) ?? .classic
        hapticFeedback   = try c.decodeIfPresent(Bool.self,           forKey: .hapticFeedback) ?? true
        controlScale     = try c.decodeIfPresent(CGFloat.self,        forKey: .controlScale) ?? 1.0
        soundEnabled     = try c.decodeIfPresent(Bool.self,           forKey: .soundEnabled) ?? true
        volume           = try c.decodeIfPresent(Float.self,          forKey: .volume) ?? 0.8
        audioLatency     = try c.decodeIfPresent(AudioLatency.self,   forKey: .audioLatency) ?? .medium
        speedLimit       = try c.decodeIfPresent(Bool.self,           forKey: .speedLimit) ?? true
        skipFrames       = try c.decodeIfPresent(Int.self,            forKey: .skipFrames) ?? 0
        threaded         = try c.decodeIfPresent(Bool.self,           forKey: .threaded) ?? true
        orientation      = try c.decodeIfPresent(DeviceOrientation.self, forKey: .orientation) ?? .auto
        brightness       = try c.decodeIfPresent(CGFloat.self,        forKey: .brightness) ?? 1.0
        colorCorrection  = try c.decodeIfPresent(Bool.self,           forKey: .colorCorrection) ?? false
        showFPS          = try c.decodeIfPresent(Bool.self,           forKey: .showFPS) ?? false
        showStatusBar    = try c.decodeIfPresent(Bool.self,           forKey: .showStatusBar) ?? false
        autoSave         = try c.decodeIfPresent(Bool.self,           forKey: .autoSave) ?? true
        autoSaveInterval = try c.decodeIfPresent(TimeInterval.self,   forKey: .autoSaveInterval) ?? 300
    }

    func encode(to encoder: Encoder) throws {
        var c = encoder.container(keyedBy: CodingKeys.self)
        try c.encode(screenLayout, forKey: .screenLayout)
        try c.encode(topScreenScale, forKey: .topScreenScale)
        try c.encode(screenGap, forKey: .screenGap)
        try c.encode(screenFilter, forKey: .screenFilter)
        try c.encode(showTouchIndicator, forKey: .showTouchIndicator)
        try c.encode(controlOpacity, forKey: .controlOpacity)
        try c.encode(controlLayout, forKey: .controlLayout)
        try c.encode(hapticFeedback, forKey: .hapticFeedback)
        try c.encode(controlScale, forKey: .controlScale)
        try c.encode(soundEnabled, forKey: .soundEnabled)
        try c.encode(volume, forKey: .volume)
        try c.encode(audioLatency, forKey: .audioLatency)
        try c.encode(speedLimit, forKey: .speedLimit)
        try c.encode(skipFrames, forKey: .skipFrames)
        try c.encode(threaded, forKey: .threaded)
        try c.encode(orientation, forKey: .orientation)
        try c.encode(brightness, forKey: .brightness)
        try c.encode(colorCorrection, forKey: .colorCorrection)
        try c.encode(showFPS, forKey: .showFPS)
        try c.encode(showStatusBar, forKey: .showStatusBar)
        try c.encode(autoSave, forKey: .autoSave)
        try c.encode(autoSaveInterval, forKey: .autoSaveInterval)
    }

    private var settingsURL: URL {
        Game.libraryURL.appendingPathComponent("settings.json")
    }

    func saveToDisk() {
        if let data = try? JSONEncoder().encode(self) {
            try? data.write(to: settingsURL)
        }
    }

    private func loadFromDisk() {
        guard let data = try? Data(contentsOf: settingsURL),
              let loaded = try? JSONDecoder().decode(AppSettings.self, from: data) else { return }
        screenLayout = loaded.screenLayout
        topScreenScale = loaded.topScreenScale
        screenGap = loaded.screenGap
        screenFilter = loaded.screenFilter
        showTouchIndicator = loaded.showTouchIndicator
        controlOpacity = loaded.controlOpacity
        controlLayout = loaded.controlLayout
        hapticFeedback = loaded.hapticFeedback
        controlScale = loaded.controlScale
        soundEnabled = loaded.soundEnabled
        volume = loaded.volume
        audioLatency = loaded.audioLatency
        speedLimit = loaded.speedLimit
        skipFrames = loaded.skipFrames
        threaded = loaded.threaded
        orientation = loaded.orientation
        brightness = loaded.brightness
        colorCorrection = loaded.colorCorrection
        showFPS = loaded.showFPS
        showStatusBar = loaded.showStatusBar
        autoSave = loaded.autoSave
        autoSaveInterval = loaded.autoSaveInterval
    }
}
