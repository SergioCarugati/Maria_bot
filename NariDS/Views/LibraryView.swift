import SwiftUI
import UniformTypeIdentifiers

struct LibraryView: View {
    @EnvironmentObject var state: EmulatorState
    @State private var games: [Game] = []
    @State private var showImporter = false
    @State private var showSettings = false
    @State private var searchText = ""
    @State private var sortMode: SortMode = .lastPlayed
    @State private var viewStyle: ViewStyle = .grid
    @State private var showDeleteAlert = false
    @State private var gameToDelete: Game?

    enum SortMode: String, CaseIterable {
        case lastPlayed = "Last Played"
        case alphabetical = "A-Z"
        case favorites = "Favorites"
    }

    enum ViewStyle { case grid, list }

    var filteredGames: [Game] {
        var result = games
        if !searchText.isEmpty {
            result = result.filter { $0.displayTitle.localizedCaseInsensitiveContains(searchText) }
        }
        switch sortMode {
        case .lastPlayed:
            result.sort { a, b in
                if let al = a.lastPlayed, let bl = b.lastPlayed { return al > bl }
                return a.lastPlayed != nil
            }
        case .alphabetical:
            result.sort { $0.displayTitle < $1.displayTitle }
        case .favorites:
            result.sort { a, b in
                if a.isFavorite != b.isFavorite { return a.isFavorite }
                return a.displayTitle < b.displayTitle
            }
        }
        return result
    }

    var body: some View {
        NavigationView {
            ZStack {
                Color(white: 0.06).ignoresSafeArea()

                if games.isEmpty {
                    EmptyLibraryView(onImport: { showImporter = true })
                } else {
                    Group {
                        if viewStyle == .grid {
                            GameGridView(games: filteredGames, onSelect: launchGame, onDelete: confirmDelete)
                        } else {
                            GameListView(games: filteredGames, onSelect: launchGame, onDelete: confirmDelete)
                        }
                    }
                    .searchable(text: $searchText, prompt: "Search games...")
                }
            }
            .navigationTitle("NariDS")
            .navigationBarTitleDisplayMode(.large)
            .toolbar {
                ToolbarItemGroup(placement: .navigationBarLeading) {
                    Button(action: { showSettings = true }) {
                        Image(systemName: "gear")
                            .foregroundColor(.white)
                    }
                }
                ToolbarItemGroup(placement: .navigationBarTrailing) {
                    // Sort menu
                    Menu {
                        ForEach(SortMode.allCases, id: \.self) { mode in
                            Button {
                                sortMode = mode
                            } label: {
                                Label(mode.rawValue, systemImage: sortMode == mode ? "checkmark" : "")
                            }
                        }
                    } label: {
                        Image(systemName: "arrow.up.arrow.down")
                            .foregroundColor(.white)
                    }

                    // View toggle
                    Button {
                        viewStyle = viewStyle == .grid ? .list : .grid
                    } label: {
                        Image(systemName: viewStyle == .grid ? "list.bullet" : "square.grid.2x2")
                            .foregroundColor(.white)
                    }

                    // Import
                    Button {
                        showImporter = true
                    } label: {
                        Image(systemName: "plus")
                            .foregroundColor(.white)
                            .font(.system(size: 18, weight: .bold))
                    }
                }
            }
        }
        .navigationViewStyle(.stack)
        .onAppear { loadGames() }
        .fileImporter(
            isPresented: $showImporter,
            allowedContentTypes: [UTType(filenameExtension: "nds") ?? .data],
            allowsMultipleSelection: true
        ) { result in
            handleImport(result)
        }
        .sheet(isPresented: $showSettings) {
            SettingsView()
                .environmentObject(state)
        }
        .alert("Delete Game?", isPresented: $showDeleteAlert, presenting: gameToDelete) { game in
            Button("Delete", role: .destructive) { deleteGame(game) }
            Button("Cancel", role: .cancel) {}
        } message: { game in
            Text("Remove \"\(game.displayTitle)\" from your library? Save files will be preserved.")
        }
    }

    private func loadGames() {
        games = Game.loadLibrary()
    }

    private func launchGame(_ game: Game) {
        state.loadGame(game)
    }

    private func confirmDelete(_ game: Game) {
        gameToDelete = game
        showDeleteAlert = true
    }

    private func deleteGame(_ game: Game) {
        try? FileManager.default.removeItem(at: game.url)
        games.removeAll { $0.id == game.id }
    }

    private func handleImport(_ result: Result<[URL], Error>) {
        guard case .success(let urls) = result else { return }
        let docs = Game.libraryURL

        for url in urls {
            _ = url.startAccessingSecurityScopedResource()
            defer { url.stopAccessingSecurityScopedResource() }

            let dest = docs.appendingPathComponent(url.lastPathComponent)
            try? FileManager.default.copyItem(at: url, to: dest)
        }
        loadGames()
    }
}

// MARK: - Game Grid

struct GameGridView: View {
    let games: [Game]
    let onSelect: (Game) -> Void
    let onDelete: (Game) -> Void

    let columns = [GridItem(.adaptive(minimum: 140), spacing: 16)]

    var body: some View {
        ScrollView {
            LazyVGrid(columns: columns, spacing: 16) {
                ForEach(games) { game in
                    GameCardView(game: game)
                        .onTapGesture { onSelect(game) }
                        .contextMenu {
                            Button {
                                onSelect(game)
                            } label: {
                                Label("Play", systemImage: "play.fill")
                            }
                            Divider()
                            Button(role: .destructive) {
                                onDelete(game)
                            } label: {
                                Label("Delete", systemImage: "trash")
                            }
                        }
                }
            }
            .padding(16)
        }
    }
}

struct GameCardView: View {
    let game: Game
    @State private var isPressed = false

    var body: some View {
        VStack(spacing: 0) {
            // Artwork
            ZStack {
                RoundedRectangle(cornerRadius: 12)
                    .fill(LinearGradient(
                        colors: [Color(white: 0.15), Color(white: 0.08)],
                        startPoint: .topLeading, endPoint: .bottomTrailing
                    ))
                    .aspectRatio(1.0, contentMode: .fit)

                VStack(spacing: 8) {
                    Image(systemName: "gamecontroller.fill")
                        .font(.system(size: 40))
                        .foregroundColor(.white.opacity(0.3))
                    Text("NDS")
                        .font(.caption2)
                        .foregroundColor(.white.opacity(0.2))
                        .fontWeight(.bold)
                }

                if game.isFavorite {
                    VStack {
                        HStack {
                            Spacer()
                            Image(systemName: "star.fill")
                                .foregroundColor(.yellow)
                                .padding(8)
                        }
                        Spacer()
                    }
                }
            }
            .overlay(
                RoundedRectangle(cornerRadius: 12)
                    .stroke(Color.white.opacity(0.05), lineWidth: 1)
            )

            // Title
            Text(game.displayTitle)
                .font(.caption)
                .fontWeight(.medium)
                .foregroundColor(.white)
                .lineLimit(2)
                .multilineTextAlignment(.center)
                .padding(.horizontal, 8)
                .padding(.vertical, 8)
        }
        .background(Color(white: 0.1))
        .cornerRadius(14)
        .scaleEffect(isPressed ? 0.96 : 1.0)
        .animation(.spring(response: 0.2), value: isPressed)
        .onLongPressGesture(minimumDuration: 0.1, pressing: { pressing in
            withAnimation { isPressed = pressing }
        }, perform: {})
    }
}

// MARK: - Game List

struct GameListView: View {
    let games: [Game]
    let onSelect: (Game) -> Void
    let onDelete: (Game) -> Void

    var body: some View {
        List {
            ForEach(games) { game in
                GameRowView(game: game)
                    .contentShape(Rectangle())
                    .onTapGesture { onSelect(game) }
                    .swipeActions(edge: .trailing, allowsFullSwipe: false) {
                        Button(role: .destructive) {
                            onDelete(game)
                        } label: {
                            Label("Delete", systemImage: "trash")
                        }
                    }
                    .listRowBackground(Color(white: 0.1))
                    .listRowSeparatorTint(Color.white.opacity(0.1))
            }
        }
        .listStyle(.plain)
        .scrollContentBackground(.hidden)
    }
}

struct GameRowView: View {
    let game: Game

    var body: some View {
        HStack(spacing: 14) {
            ZStack {
                RoundedRectangle(cornerRadius: 8)
                    .fill(Color(white: 0.15))
                    .frame(width: 56, height: 56)
                Image(systemName: "gamecontroller.fill")
                    .foregroundColor(.white.opacity(0.4))
            }

            VStack(alignment: .leading, spacing: 4) {
                Text(game.displayTitle)
                    .foregroundColor(.white)
                    .fontWeight(.medium)
                    .lineLimit(1)

                if let last = game.lastPlayed {
                    Text("Played \(last.formatted(.relative(presentation: .named)))")
                        .font(.caption)
                        .foregroundColor(.gray)
                } else {
                    Text("Never played")
                        .font(.caption)
                        .foregroundColor(.gray)
                }
            }

            Spacer()

            if game.isFavorite {
                Image(systemName: "star.fill").foregroundColor(.yellow)
            }
            Image(systemName: "chevron.right").foregroundColor(.gray).font(.caption)
        }
        .padding(.vertical, 6)
    }
}

// MARK: - Empty State

struct EmptyLibraryView: View {
    let onImport: () -> Void

    var body: some View {
        VStack(spacing: 28) {
            Spacer()

            Image(systemName: "gamecontroller")
                .font(.system(size: 72))
                .foregroundColor(.white.opacity(0.15))

            VStack(spacing: 10) {
                Text("No Games Yet")
                    .font(.title2)
                    .fontWeight(.bold)
                    .foregroundColor(.white)

                Text("Add .nds ROM files to get started.\nMake sure you own the games you play.")
                    .font(.body)
                    .foregroundColor(.gray)
                    .multilineTextAlignment(.center)
                    .padding(.horizontal, 40)
            }

            Button(action: onImport) {
                Label("Import ROMs", systemImage: "plus.circle.fill")
                    .font(.headline)
                    .foregroundColor(.white)
                    .padding(.horizontal, 28)
                    .padding(.vertical, 14)
                    .background(Color.blue)
                    .cornerRadius(14)
            }

            Text("You can also add files via Files app or iTunes File Sharing")
                .font(.caption)
                .foregroundColor(.gray.opacity(0.7))
                .multilineTextAlignment(.center)
                .padding(.horizontal, 40)

            Spacer()
        }
    }
}
