import SwiftUI

struct SaveStateView: View {
    @EnvironmentObject var state: EmulatorState
    @Environment(\.dismiss) var dismiss

    let columns = [GridItem(.adaptive(minimum: 150), spacing: 16)]

    var body: some View {
        NavigationView {
            ZStack {
                Color(white: 0.06).ignoresSafeArea()

                ScrollView {
                    LazyVGrid(columns: columns, spacing: 16) {
                        ForEach(0..<9) { slot in
                            SaveSlotView(slot: slot)
                        }
                    }
                    .padding(16)
                }
            }
            .navigationTitle("Save States")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .navigationBarLeading) {
                    Button("Close") { dismiss() }.foregroundColor(.white)
                }
            }
        }
    }
}

struct SaveSlotView: View {
    @EnvironmentObject var state: EmulatorState
    let slot: Int
    @State private var showConfirm = false
    @State private var confirmAction: ConfirmAction = .save

    enum ConfirmAction { case save, load, delete }

    var savedState: SaveState? {
        state.savedStates.first { $0.slot == slot }
    }

    var body: some View {
        VStack(spacing: 0) {
            // Thumbnail or placeholder
            ZStack {
                Rectangle()
                    .fill(Color(white: 0.12))
                    .aspectRatio(256.0/192.0, contentMode: .fit)

                if let saved = savedState {
                    if let thumb = saved.thumbnail {
                        Image(uiImage: thumb)
                            .resizable()
                            .aspectRatio(contentMode: .fill)
                    } else if let screen = state.topScreenImage {
                        Image(uiImage: screen)
                            .resizable()
                            .aspectRatio(contentMode: .fill)
                    } else {
                        slotEmptyContent
                    }
                } else {
                    slotEmptyContent
                }
            }
            .cornerRadius(8)
            .overlay(
                RoundedRectangle(cornerRadius: 8)
                    .stroke(Color.white.opacity(0.1), lineWidth: 1)
            )

            // Info
            VStack(spacing: 4) {
                Text("Slot \(slot + 1)")
                    .font(.caption)
                    .fontWeight(.semibold)
                    .foregroundColor(.white)

                if let saved = savedState {
                    Text(saved.date.formatted(date: .abbreviated, time: .shortened))
                        .font(.caption2)
                        .foregroundColor(.gray)
                } else {
                    Text("Empty")
                        .font(.caption2)
                        .foregroundColor(.gray)
                }
            }
            .padding(.vertical, 8)

            // Action buttons
            HStack(spacing: 8) {
                // Save
                Button {
                    confirmAction = .save
                    showConfirm = true
                } label: {
                    Label("Save", systemImage: "square.and.arrow.down")
                        .font(.caption)
                        .foregroundColor(.white)
                        .padding(.horizontal, 10)
                        .padding(.vertical, 6)
                        .background(Color.blue.opacity(0.8))
                        .cornerRadius(8)
                }

                // Load (only if slot has data)
                if savedState != nil {
                    Button {
                        confirmAction = .load
                        showConfirm = true
                    } label: {
                        Label("Load", systemImage: "square.and.arrow.up")
                            .font(.caption)
                            .foregroundColor(.white)
                            .padding(.horizontal, 10)
                            .padding(.vertical, 6)
                            .background(Color.green.opacity(0.8))
                            .cornerRadius(8)
                    }
                }
            }
            .padding(.bottom, 8)
        }
        .background(Color(white: 0.1))
        .cornerRadius(12)
        .confirmationDialog(confirmTitle, isPresented: $showConfirm) {
            switch confirmAction {
            case .save:
                Button("Save to Slot \(slot + 1)") {
                    state.saveState(slot: slot)
                }
                Button("Cancel", role: .cancel) {}
            case .load:
                Button("Load Slot \(slot + 1)", role: .destructive) {
                    state.loadState(slot: slot)
                }
                Button("Cancel", role: .cancel) {}
            case .delete:
                Button("Delete", role: .destructive) {
                    if let game = state.currentGame {
                        SaveState.delete(gameID: game.id, slot: slot)
                        state.savedStates.removeAll { $0.slot == slot }
                    }
                }
                Button("Cancel", role: .cancel) {}
            }
        }
    }

    var confirmTitle: String {
        switch confirmAction {
        case .save:   return savedState != nil ? "Overwrite save?" : "Save to slot \(slot + 1)?"
        case .load:   return "Load from slot \(slot + 1)? Current progress will be lost."
        case .delete: return "Delete save in slot \(slot + 1)?"
        }
    }

    var slotEmptyContent: some View {
        VStack(spacing: 4) {
            Image(systemName: "square.dashed")
                .font(.system(size: 24))
                .foregroundColor(.white.opacity(0.2))
            Text("Empty")
                .font(.caption2)
                .foregroundColor(.white.opacity(0.15))
        }
    }
}
