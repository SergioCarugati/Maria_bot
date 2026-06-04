import SwiftUI
import UniformTypeIdentifiers

// MARK: - Screen Recording / Screenshot

extension EmulatorState {
    func captureScreenshot() -> UIImage? {
        guard let top = topScreenImage, let bot = bottomScreenImage else { return nil }
        let size = CGSize(width: 256, height: 192 * 2 + 4)
        UIGraphicsBeginImageContextWithOptions(size, true, 1.0)
        defer { UIGraphicsEndImageContext() }

        top.draw(in: CGRect(x: 0, y: 0, width: 256, height: 192))
        UIColor.black.setFill()
        UIRectFill(CGRect(x: 0, y: 192, width: 256, height: 4))
        bot.draw(in: CGRect(x: 0, y: 196, width: 256, height: 192))

        return UIGraphicsGetImageFromCurrentImageContext()
    }

    func saveScreenshot() {
        guard let img = captureScreenshot() else { return }
        UIImageWriteToSavedPhotosAlbum(img, nil, nil, nil)
    }
}

// MARK: - ROM Import Document Picker

struct ROMImportButton: View {
    @State private var showPicker = false
    let onImport: ([URL]) -> Void

    var body: some View {
        Button {
            showPicker = true
        } label: {
            Label("Import ROM", systemImage: "square.and.arrow.down")
        }
        .fileImporter(
            isPresented: $showPicker,
            allowedContentTypes: [UTType(filenameExtension: "nds") ?? .data],
            allowsMultipleSelection: true
        ) { result in
            guard case .success(let urls) = result else { return }
            let docs = Game.libraryURL
            var imported: [URL] = []
            for url in urls {
                _ = url.startAccessingSecurityScopedResource()
                defer { url.stopAccessingSecurityScopedResource() }
                let dest = docs.appendingPathComponent(url.lastPathComponent)
                do {
                    if FileManager.default.fileExists(atPath: dest.path) {
                        try FileManager.default.removeItem(at: dest)
                    }
                    try FileManager.default.copyItem(at: url, to: dest)
                    imported.append(dest)
                } catch {
                    print("Import failed: \(error)")
                }
            }
            onImport(imported)
        }
    }
}

// MARK: - Share Save State

extension SaveState {
    func shareData() -> [Any] {
        let fileName = "SaveState_Slot\(slot + 1).nss"
        let tmpURL = FileManager.default.temporaryDirectory.appendingPathComponent(fileName)
        try? data.write(to: tmpURL)
        return [tmpURL]
    }
}

// MARK: - URL Handler (for opening .nds files from other apps)

class AppURLHandler: NSObject {
    static let shared = AppURLHandler()
    var emulatorState: EmulatorState?

    func handle(url: URL) -> Bool {
        guard url.pathExtension.lowercased() == "nds" else { return false }

        // Copy to documents
        let dest = Game.libraryURL.appendingPathComponent(url.lastPathComponent)
        do {
            if FileManager.default.fileExists(atPath: dest.path) {
                try FileManager.default.removeItem(at: dest)
            }
            try FileManager.default.copyItem(at: url, to: dest)

            // Auto-launch
            DispatchQueue.main.asyncAfter(deadline: .now() + 0.5) {
                let game = Game(url: dest)
                self.emulatorState?.loadGame(game)
            }
            return true
        } catch {
            print("URL handler error: \(error)")
            return false
        }
    }
}
