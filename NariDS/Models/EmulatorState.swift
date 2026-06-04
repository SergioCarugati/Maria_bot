import SwiftUI
import Combine
import AVFoundation

class EmulatorState: ObservableObject {
    @Published var isRunning = false
    @Published var isPaused = false
    @Published var currentGame: Game?
    @Published var topScreenImage: UIImage?
    @Published var bottomScreenImage: UIImage?
    @Published var fps: Double = 0
    @Published var savedStates: [SaveState] = []
    @Published var cheats: [CheatEntry] = []
    @Published var settings = AppSettings()

    let emulator: NDSEmulator
    private var audioEngine: NDSAudioEngine
    private var fpsTimer: Timer?
    private var frameCount = 0
    private var lastFPSTime = Date()

    init() {
        emulator = NDSEmulator()
        audioEngine = NDSAudioEngine()
        setupCallbacks()
    }

    private func setupCallbacks() {
        emulator.setFrameCallback { [weak self] topPixels, bottomPixels in
            guard let self else { return }
            let w = 256, h = 192

            let topImg = self.makeImage(pixels: topPixels, width: w, height: h)
            let botImg = self.makeImage(pixels: bottomPixels, width: w, height: h)

            DispatchQueue.main.async {
                self.topScreenImage = topImg
                self.bottomScreenImage = botImg
                self.frameCount += 1

                let now = Date()
                let elapsed = now.timeIntervalSince(self.lastFPSTime)
                if elapsed >= 1.0 {
                    self.fps = Double(self.frameCount) / elapsed
                    self.frameCount = 0
                    self.lastFPSTime = now
                }
            }
        }

        emulator.setAudioCallback { [weak self] samples, count in
            self?.audioEngine.queueSamples(samples, count: Int(count))
        }
    }

    private func makeImage(pixels: UnsafePointer<UInt32>, width: Int, height: Int) -> UIImage? {
        let colorSpace = CGColorSpaceCreateDeviceRGB()
        let bitmapInfo = CGBitmapInfo(rawValue: CGImageAlphaInfo.noneSkipFirst.rawValue | CGBitmapInfo.byteOrder32Little.rawValue)

        guard let context = CGContext(
            data: UnsafeMutableRawPointer(mutating: pixels),
            width: width,
            height: height,
            bitsPerComponent: 8,
            bytesPerRow: width * 4,
            space: colorSpace,
            bitmapInfo: bitmapInfo.rawValue
        ) else { return nil }

        guard let cgImage = context.makeImage() else { return nil }
        return UIImage(cgImage: cgImage)
    }

    func loadGame(_ game: Game) {
        guard let data = try? Data(contentsOf: game.url) else { return }
        stopEmulation()

        if emulator.loadROM(data) {
            currentGame = game
            savedStates = SaveState.load(for: game)
            loadCheats(for: game)
            startEmulation()
        }
    }

    func startEmulation() {
        guard !isRunning else { return }
        emulator.startEmulation()
        audioEngine.start()
        isRunning = true
        isPaused = false
    }

    func pauseEmulation() {
        guard isRunning && !isPaused else { return }
        emulator.pauseEmulation()
        audioEngine.pause()
        isPaused = true
    }

    func resumeEmulation() {
        guard isPaused else { return }
        emulator.startEmulation()
        audioEngine.start()
        isPaused = false
    }

    func stopEmulation() {
        emulator.stopEmulation()
        audioEngine.stop()
        isRunning = false
        isPaused = false
    }

    func resetGame() {
        emulator.reset()
        if let game = currentGame,
           let data = try? Data(contentsOf: game.url) {
            _ = emulator.loadROM(data)
        }
    }

    // Save states
    func saveState(slot: Int) {
        guard let game = currentGame, let data = emulator.saveStateToData() else { return }
        let state = SaveState(gameID: game.id, slot: slot, date: Date(), data: data)
        state.save()

        if let idx = savedStates.firstIndex(where: { $0.slot == slot }) {
            savedStates[idx] = state
        } else {
            savedStates.append(state)
            savedStates.sort { $0.slot < $1.slot }
        }
    }

    func loadState(slot: Int) {
        guard let state = savedStates.first(where: { $0.slot == slot }) else { return }
        _ = emulator.loadStateFromData(state.data)
    }

    // Cheats
    func loadCheats(for game: Game) {
        cheats = CheatEntry.load(for: game.id)
        applyAllCheats()
    }

    func applyAllCheats() {
        emulator.clearCheats()
        for cheat in cheats where cheat.enabled {
            emulator.addCheat(withName: cheat.name, codes: cheat.codes.map { NSNumber(value: $0) })
        }
    }

    func addCheat(_ cheat: CheatEntry) {
        cheats.append(cheat)
        if let game = currentGame {
            CheatEntry.save(cheats, for: game.id)
        }
        applyAllCheats()
    }

    func toggleCheat(_ cheat: CheatEntry) {
        if let idx = cheats.firstIndex(where: { $0.id == cheat.id }) {
            cheats[idx].enabled.toggle()
            if let game = currentGame {
                CheatEntry.save(cheats, for: game.id)
            }
            applyAllCheats()
        }
    }

    // Input
    func pressButton(_ button: NDSButton) { emulator.pressButton(button) }
    func releaseButton(_ button: NDSButton) { emulator.releaseButton(button) }
    func touchAt(x: UInt16, y: UInt16) { emulator.touch(atX: x, y: y) }
    func releaseTouch() { emulator.releaseTouchScreen() }
}

// MARK: - Audio Engine

class NDSAudioEngine {
    private var engine = AVAudioEngine()
    private var playerNode = AVAudioPlayerNode()
    private var audioFormat: AVAudioFormat
    private var isStarted = false
    private let queue = DispatchQueue(label: "audio", qos: .userInteractive)

    init() {
        audioFormat = AVAudioFormat(commonFormat: .pcmFormatInt16,
                                     sampleRate: 32768,
                                     channels: 2,
                                     interleaved: true)!
        engine.attach(playerNode)
        engine.connect(playerNode, to: engine.mainMixerNode, format: audioFormat)
    }

    func start() {
        guard !isStarted else { return }
        do {
            try engine.start()
            playerNode.play()
            isStarted = true
        } catch { print("Audio engine start failed: \(error)") }
    }

    func pause() { playerNode.pause() }

    func stop() {
        playerNode.stop()
        engine.stop()
        isStarted = false
    }

    func queueSamples(_ samples: UnsafePointer<Int16>, count: Int) {
        guard isStarted else { return }
        guard let buffer = AVAudioPCMBuffer(pcmFormat: audioFormat,
                                            frameCapacity: AVAudioFrameCount(count)) else { return }
        buffer.frameLength = AVAudioFrameCount(count)
        let dst = buffer.int16ChannelData![0]
        memcpy(dst, samples, count * 2 * MemoryLayout<Int16>.size)
        playerNode.scheduleBuffer(buffer, completionHandler: nil)
    }
}
