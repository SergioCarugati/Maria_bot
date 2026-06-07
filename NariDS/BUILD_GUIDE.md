# NariDS - Nintendo DS Emulator for iPhone

## Project Structure

```
NariDS/
├── Core/               # C++ emulation engine
│   ├── include/        # Header files
│   │   ├── Types.h     # Type definitions
│   │   ├── ARM.h       # CPU headers
│   │   ├── Memory.h    # Memory system
│   │   ├── GPU.h       # Graphics
│   │   ├── SPU.h       # Audio
│   │   └── NDS.h       # Main system
│   ├── ARM.cpp         # ARM7/ARM9 CPU interpreter
│   ├── Memory.cpp      # Memory management
│   ├── GPU.cpp         # 2D/3D GPU rendering
│   ├── SPU.cpp         # Sound processing
│   └── NDS.cpp         # System orchestration
├── Bridge/             # Objective-C++ Swift bridge
│   ├── NDSBridge.h
│   └── NDSBridge.mm
├── Views/              # SwiftUI interface
│   ├── NariDSApp.swift
│   ├── ContentView.swift
│   ├── LibraryView.swift
│   ├── EmulatorView.swift
│   ├── ControlPadView.swift
│   ├── SaveStateView.swift
│   ├── CheatView.swift
│   └── SettingsView.swift
├── Models/             # Data models
│   ├── EmulatorState.swift
│   ├── Game.swift
│   └── AppSettings.swift
├── Shaders/
│   └── NDSShaders.metal
└── Resources/
    ├── Info.plist
    └── NariDS.xcconfig
```

## How to Build

### Requirements
- macOS 13+ with Xcode 15+
- iOS 16+ device (iPhone or iPad)
- Apple Developer account (free or paid)

### Steps

1. **Open Xcode** and create a new iOS App project:
   - Product Name: `NariDS`
   - Interface: `SwiftUI`
   - Language: `Swift`

2. **Add all source files** to the project:
   - Drag the `Core/` folder → set as C++ files
   - Drag `Bridge/NDSBridge.mm` → C++ source
   - Drag `Bridge/NDSBridge.h` → make accessible in bridging header
   - Drag all `Views/*.swift` and `Models/*.swift`
   - Add `Shaders/NDSShaders.metal`

3. **Configure bridging header**:
   Create `NariDS-Bridging-Header.h`:
   ```objc
   #import "NDSBridge.h"
   ```
   Set `SWIFT_OBJC_BRIDGING_HEADER = NariDS/NariDS-Bridging-Header.h` in build settings.

4. **Build settings**:
   - C++ Language Dialect: `C++17`
   - C++ Standard Library: `libc++`
   - Enable Metal: Yes (already included in iOS SDK)

5. **Sign and deploy**:
   - Set your Team ID
   - Connect your iPhone
   - Build & Run (⌘R)

### Adding ROMs

ROMs can be added via:
1. **Files app**: Copy `.nds` files to the NariDS folder in Files
2. **iTunes File Sharing**: Connect iPhone to Mac, drag files
3. **In-app importer**: Tap + in the library

> Note: Only use ROMs for games you legally own.

## Features

### Screen Layout
- **Adjustable Top Screen Size**: Slider from 60% to 200% relative size
- **Portrait mode**: Top screen above, touch screen below
- **Landscape mode**: Side-by-side with D-pad and buttons flanking
- **Screen gap**: Configurable spacing between screens

### Controls
- Full D-Pad with diagonal support
- A, B, X, Y face buttons
- L and R shoulder buttons
- Start and Select
- Touch screen input with visual feedback
- Haptic feedback

### Emulation
- Dual ARM CPU (ARM9 + ARM7)
- Full memory management (ITCM/DTCM/RAM/VRAM)
- 2D graphics engines (BG modes 0-5, sprites)
- Basic 3D graphics
- 16-channel sound (PCM8, PCM16, ADPCM, PSG/Noise)
- Full I/O registers
- DMA transfers
- Timer support
- IPC communication

### Save States
- 9 save slots per game
- Thumbnail preview
- Automatic timestamps

### Cheats
- Action Replay code support
- Enable/disable per code
- Persistent storage

### Settings
- Screen size and filter options (Nearest, Bilinear, LCD, CRT)
- Control opacity and size
- Haptic feedback
- Sound volume and latency
- FPS display
- Auto-save support

## Distribution

### Sideloading (Free, no App Store)
- Use **AltStore** or **Sideloadly**
- Requires computer connection every 7 days (free Apple ID)
- Or paid developer account for 365 days

### TestFlight
- Requires Apple Developer Program ($99/year)
- Can share with up to 10,000 testers

### App Store
- Emulators are now permitted since April 2024
- Requires Apple Developer Program
- App review process applies

## Known Limitations
- 3D graphics are simplified (basic flat shading, no texture mapping)
- Some games may have compatibility issues
- Wi-Fi/multiplayer not supported
- Microphone input basic support only
