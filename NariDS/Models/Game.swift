import Foundation
import UIKit

struct Game: Identifiable, Codable, Equatable {
    let id: String
    let title: String
    let url: URL
    var lastPlayed: Date?
    var playTime: TimeInterval
    var artworkURL: URL?
    var isFavorite: Bool

    init(url: URL) {
        self.url = url
        self.title = url.deletingPathExtension().lastPathComponent
        self.id = url.lastPathComponent
        self.lastPlayed = nil
        self.playTime = 0
        self.isFavorite = false
    }

    var displayTitle: String {
        title.isEmpty ? id : title
    }

    // MARK: - Library management

    static var libraryURL: URL {
        FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)[0]
    }

    static func loadLibrary() -> [Game] {
        let url = libraryURL
        let fm = FileManager.default
        guard let contents = try? fm.contentsOfDirectory(at: url,
                                                          includingPropertiesForKeys: nil) else {
            return []
        }

        let roms = contents.filter { $0.pathExtension.lowercased() == "nds" }
        var games = roms.map { Game(url: $0) }

        // Load metadata
        if let data = try? Data(contentsOf: metadataURL),
           let saved = try? JSONDecoder().decode([String: GameMetadata].self, from: data) {
            for i in games.indices {
                if let meta = saved[games[i].id] {
                    games[i].lastPlayed = meta.lastPlayed
                    games[i].playTime   = meta.playTime
                    games[i].isFavorite = meta.isFavorite
                }
            }
        }

        return games.sorted { a, b in
            if a.isFavorite != b.isFavorite { return a.isFavorite }
            if let al = a.lastPlayed, let bl = b.lastPlayed { return al > bl }
            if a.lastPlayed != nil { return true }
            return a.title < b.title
        }
    }

    private static var metadataURL: URL {
        libraryURL.appendingPathComponent(".metadata.json")
    }

    struct GameMetadata: Codable {
        var lastPlayed: Date?
        var playTime: TimeInterval
        var isFavorite: Bool
    }

    func saveMetadata() {
        var all: [String: GameMetadata] = [:]
        if let data = try? Data(contentsOf: Game.metadataURL),
           let existing = try? JSONDecoder().decode([String: GameMetadata].self, from: data) {
            all = existing
        }
        all[id] = GameMetadata(lastPlayed: lastPlayed, playTime: playTime, isFavorite: isFavorite)
        if let data = try? JSONEncoder().encode(all) {
            try? data.write(to: Game.metadataURL)
        }
    }
}

// MARK: - Save State

struct SaveState: Identifiable {
    let id: UUID
    let gameID: String
    let slot: Int
    let date: Date
    let data: Data
    var thumbnail: UIImage?

    init(gameID: String, slot: Int, date: Date, data: Data, thumbnail: UIImage? = nil) {
        self.id = UUID()
        self.gameID = gameID
        self.slot = slot
        self.date = date
        self.data = data
        self.thumbnail = thumbnail
    }

    private static func url(for gameID: String, slot: Int) -> URL {
        Game.libraryURL
            .appendingPathComponent("saves")
            .appendingPathComponent("\(gameID)_slot\(slot).nss")
    }

    private static func thumbURL(for gameID: String, slot: Int) -> URL {
        Game.libraryURL
            .appendingPathComponent("saves")
            .appendingPathComponent("\(gameID)_slot\(slot).png")
    }

    func save() {
        let dir = Game.libraryURL.appendingPathComponent("saves")
        try? FileManager.default.createDirectory(at: dir, withIntermediateDirectories: true)
        try? data.write(to: SaveState.url(for: gameID, slot: slot))
        if let thumb = thumbnail, let png = thumb.pngData() {
            try? png.write(to: SaveState.thumbURL(for: gameID, slot: slot))
        }
    }

    static func load(for game: Game) -> [SaveState] {
        var states: [SaveState] = []
        for slot in 0..<9 {
            let url = SaveState.url(for: game.id, slot: slot)
            if let data = try? Data(contentsOf: url) {
                let attrs = try? FileManager.default.attributesOfItem(atPath: url.path)
                let date = attrs?[.modificationDate] as? Date ?? Date()
                let thumbURL = SaveState.thumbURL(for: game.id, slot: slot)
                let thumb = UIImage(contentsOfFile: thumbURL.path)
                states.append(SaveState(gameID: game.id, slot: slot, date: date, data: data, thumbnail: thumb))
            }
        }
        return states
    }

    static func delete(gameID: String, slot: Int) {
        try? FileManager.default.removeItem(at: url(for: gameID, slot: slot))
        try? FileManager.default.removeItem(at: thumbURL(for: gameID, slot: slot))
    }
}

// MARK: - Cheat Entry

struct CheatEntry: Identifiable, Codable {
    var id: UUID
    var name: String
    var codes: [UInt32]
    var enabled: Bool
    var description: String

    init(name: String, codes: [UInt32], enabled: Bool = false, description: String = "") {
        self.id = UUID()
        self.name = name
        self.codes = codes
        self.enabled = enabled
        self.description = description
    }

    private static func url(for gameID: String) -> URL {
        Game.libraryURL
            .appendingPathComponent("cheats")
            .appendingPathComponent("\(gameID).json")
    }

    static func load(for gameID: String) -> [CheatEntry] {
        guard let data = try? Data(contentsOf: url(for: gameID)),
              let cheats = try? JSONDecoder().decode([CheatEntry].self, from: data) else {
            return []
        }
        return cheats
    }

    static func save(_ cheats: [CheatEntry], for gameID: String) {
        let dir = Game.libraryURL.appendingPathComponent("cheats")
        try? FileManager.default.createDirectory(at: dir, withIntermediateDirectories: true)
        if let data = try? JSONEncoder().encode(cheats) {
            try? data.write(to: url(for: gameID))
        }
    }
}
