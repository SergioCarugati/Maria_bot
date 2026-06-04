import SwiftUI

struct CheatView: View {
    @EnvironmentObject var state: EmulatorState
    @Environment(\.dismiss) var dismiss
    @State private var showAddCheat = false
    @State private var newCheatName = ""
    @State private var newCheatCodes = ""
    @State private var newCheatDesc = ""

    var body: some View {
        NavigationView {
            ZStack {
                Color(white: 0.06).ignoresSafeArea()

                if state.cheats.isEmpty {
                    VStack(spacing: 20) {
                        Image(systemName: "star.circle")
                            .font(.system(size: 56))
                            .foregroundColor(.white.opacity(0.15))
                        Text("No Cheats")
                            .foregroundColor(.white)
                            .font(.title3).fontWeight(.semibold)
                        Text("Add Action Replay codes to enable cheats")
                            .foregroundColor(.gray)
                            .multilineTextAlignment(.center)
                    }
                } else {
                    List {
                        ForEach($state.cheats) { $cheat in
                            CheatRow(cheat: $cheat)
                                .listRowBackground(Color(white: 0.12))
                                .listRowSeparatorTint(Color.white.opacity(0.08))
                        }
                        .onDelete { idxs in
                            state.cheats.remove(atOffsets: idxs)
                            if let game = state.currentGame {
                                CheatEntry.save(state.cheats, for: game.id)
                            }
                            state.applyAllCheats()
                        }
                    }
                    .listStyle(.plain)
                    .scrollContentBackground(.hidden)
                }
            }
            .navigationTitle("Cheats")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .navigationBarLeading) {
                    Button("Close") { dismiss() }.foregroundColor(.white)
                }
                ToolbarItem(placement: .navigationBarTrailing) {
                    Button {
                        newCheatName = ""; newCheatCodes = ""; newCheatDesc = ""
                        showAddCheat = true
                    } label: {
                        Image(systemName: "plus").foregroundColor(.white)
                    }
                }
            }
            .sheet(isPresented: $showAddCheat) {
                AddCheatView(
                    name: $newCheatName,
                    codes: $newCheatCodes,
                    description: $newCheatDesc,
                    onAdd: { cheat in state.addCheat(cheat) }
                )
            }
        }
    }
}

struct CheatRow: View {
    @EnvironmentObject var state: EmulatorState
    @Binding var cheat: CheatEntry

    var body: some View {
        HStack {
            VStack(alignment: .leading, spacing: 4) {
                Text(cheat.name)
                    .foregroundColor(.white)
                    .fontWeight(.medium)
                if !cheat.description.isEmpty {
                    Text(cheat.description)
                        .font(.caption)
                        .foregroundColor(.gray)
                }
                Text("\(cheat.codes.count / 2) code pair(s)")
                    .font(.caption2)
                    .foregroundColor(.blue.opacity(0.8))
            }
            Spacer()
            Toggle("", isOn: Binding(
                get: { cheat.enabled },
                set: { _ in state.toggleCheat(cheat) }
            ))
            .labelsHidden()
            .toggleStyle(SwitchToggleStyle(tint: .blue))
        }
        .padding(.vertical, 8)
    }
}

struct AddCheatView: View {
    @Binding var name: String
    @Binding var codes: String
    @Binding var description: String
    let onAdd: (CheatEntry) -> Void
    @Environment(\.dismiss) var dismiss

    var parsedCodes: [UInt32] {
        codes
            .components(separatedBy: .whitespacesAndNewlines)
            .compactMap { UInt32($0.filter { $0.isHexDigit }, radix: 16) }
    }

    var isValid: Bool {
        !name.isEmpty && parsedCodes.count >= 2 && parsedCodes.count % 2 == 0
    }

    var body: some View {
        NavigationView {
            ZStack {
                Color(white: 0.06).ignoresSafeArea()
                Form {
                    Section("Cheat Name") {
                        TextField("e.g. Infinite Lives", text: $name)
                            .foregroundColor(.white)
                    }
                    .listRowBackground(Color(white: 0.14))

                    Section("Action Replay Codes") {
                        TextEditor(text: $codes)
                            .foregroundColor(.white)
                            .font(.system(.caption, design: .monospaced))
                            .frame(minHeight: 120)
                    }
                    .listRowBackground(Color(white: 0.14))

                    Section("Description (optional)") {
                        TextField("What does this cheat do?", text: $description)
                            .foregroundColor(.white)
                    }
                    .listRowBackground(Color(white: 0.14))

                    Section {
                        if codes.isEmpty {
                            Text("Enter Action Replay codes above\n(pairs of 8-digit hex codes)")
                                .font(.caption)
                                .foregroundColor(.gray)
                        } else {
                            Text("Parsed \(parsedCodes.count) values (\(parsedCodes.count/2) pairs)")
                                .font(.caption)
                                .foregroundColor(isValid ? .green : .red)
                        }
                    }
                    .listRowBackground(Color(white: 0.14))
                }
                .scrollContentBackground(.hidden)
            }
            .navigationTitle("Add Cheat")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .navigationBarLeading) {
                    Button("Cancel") { dismiss() }.foregroundColor(.white)
                }
                ToolbarItem(placement: .navigationBarTrailing) {
                    Button("Add") {
                        let cheat = CheatEntry(
                            name: name,
                            codes: parsedCodes,
                            enabled: true,
                            description: description
                        )
                        onAdd(cheat)
                        dismiss()
                    }
                    .disabled(!isValid)
                    .foregroundColor(isValid ? .blue : .gray)
                }
            }
        }
    }
}
