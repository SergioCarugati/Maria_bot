#import "NDSBridge.h"
#include "../Core/include/NDS.h"
#include <thread>
#include <atomic>
#include <mutex>

@interface NDSEmulator() {
    NDS* _nds;
    std::thread _emuThread;
    std::atomic<bool> _shouldRun;
    std::mutex _stateMutex;

    NDSFrameCallback _frameCallback;
    NDSAudioCallback _audioCallback;

    uint32_t _topBuffer[256 * 192];
    uint32_t _bottomBuffer[256 * 192];
}
@end

@implementation NDSEmulator

- (instancetype)init {
    self = [super init];
    if(self) {
        _nds = new NDS();
        _shouldRun = false;
        _speedMultiplier = 1.0f;
        _soundEnabled = YES;
        _running = NO;

        memset(_topBuffer, 0, sizeof(_topBuffer));
        memset(_bottomBuffer, 0, sizeof(_bottomBuffer));

        // Set up audio callback
        __weak typeof(self) weakSelf = self;
        _nds->SetAudioCallback([weakSelf](const s16* samples, int count) {
            typeof(self) strongSelf = weakSelf;
            if(strongSelf && strongSelf->_soundEnabled && strongSelf->_audioCallback) {
                strongSelf->_audioCallback(samples, count);
            }
        });

        // Set up frame callback
        _nds->SetFrameCallback([weakSelf]() {
            typeof(self) strongSelf = weakSelf;
            if(!strongSelf) return;

            const uint32_t* top    = strongSelf->_nds->gpu->GetTopScreen();
            const uint32_t* bottom = strongSelf->_nds->gpu->GetBottomScreen();

            std::lock_guard<std::mutex> lock(strongSelf->_stateMutex);
            memcpy(strongSelf->_topBuffer,    top,    256*192*4);
            memcpy(strongSelf->_bottomBuffer, bottom, 256*192*4);

            if(strongSelf->_frameCallback) {
                strongSelf->_frameCallback(strongSelf->_topBuffer, strongSelf->_bottomBuffer);
            }
        });
    }
    return self;
}

- (void)dealloc {
    [self stopEmulation];
    delete _nds;
}

- (BOOL)loadROM:(NSData *)romData {
    std::lock_guard<std::mutex> lock(_stateMutex);
    return _nds->LoadROM((const uint8_t*)romData.bytes, romData.length);
}

- (void)reset {
    std::lock_guard<std::mutex> lock(_stateMutex);
    _nds->Reset();
}

- (void)runFrame {
    if(!_nds->running) return;
    _nds->RunFrame();
}

- (void)startEmulation {
    if(_running) return;
    _running = YES;
    _shouldRun = true;

    __weak typeof(self) weakSelf = self;
    _emuThread = std::thread([weakSelf]() {
        typeof(self) strongSelf = weakSelf;
        if(!strongSelf) return;

        // 60fps = ~16.67ms per frame
        auto targetFrameTime = std::chrono::microseconds(16667);
        auto lastFrame = std::chrono::high_resolution_clock::now();

        while(strongSelf->_shouldRun.load()) {
            auto now = std::chrono::high_resolution_clock::now();
            auto elapsed = now - lastFrame;

            if(elapsed >= targetFrameTime) {
                lastFrame = now;
                std::lock_guard<std::mutex> lock(strongSelf->_stateMutex);
                if(strongSelf->_nds->running) {
                    strongSelf->_nds->RunFrame();
                }
            } else {
                // Sleep for a bit to avoid busy-waiting
                auto remaining = targetFrameTime - elapsed;
                std::this_thread::sleep_for(std::chrono::microseconds(
                    std::chrono::duration_cast<std::chrono::microseconds>(remaining).count() / 2
                ));
            }
        }
    });
}

- (void)pauseEmulation {
    _shouldRun = false;
    if(_emuThread.joinable()) _emuThread.join();
    _running = NO;
}

- (void)stopEmulation {
    _shouldRun = false;
    if(_emuThread.joinable()) _emuThread.join();
    _running = NO;
}

- (void)pressButton:(NDSButton)button {
    std::lock_guard<std::mutex> lock(_stateMutex);
    _nds->SetButtonState((uint32_t)button, true);
}

- (void)releaseButton:(NDSButton)button {
    std::lock_guard<std::mutex> lock(_stateMutex);
    _nds->SetButtonState((uint32_t)button, false);
}

- (void)touchAtX:(uint16_t)x y:(uint16_t)y {
    std::lock_guard<std::mutex> lock(_stateMutex);
    _nds->SetTouchPos(x, y, true);
}

- (void)releaseTouchScreen {
    std::lock_guard<std::mutex> lock(_stateMutex);
    _nds->SetTouchPos(0, 0, false);
}

- (void)setFrameCallback:(NDSFrameCallback)callback {
    _frameCallback = callback;
}

- (void)setAudioCallback:(NDSAudioCallback)callback {
    _audioCallback = callback;
}

- (NSData * _Nullable)saveStateToData {
    std::lock_guard<std::mutex> lock(_stateMutex);
    auto data = _nds->SaveStateToMemory();
    return [NSData dataWithBytes:data.data() length:data.size()];
}

- (BOOL)loadStateFromData:(NSData *)data {
    std::lock_guard<std::mutex> lock(_stateMutex);
    std::vector<uint8_t> vec((const uint8_t*)data.bytes, (const uint8_t*)data.bytes + data.length);
    return _nds->LoadStateFromMemory(vec);
}

- (void)addCheatWithName:(NSString *)name codes:(NSArray<NSNumber *> *)codes {
    NDS::CheatCode cheat;
    cheat.name = name.UTF8String;
    cheat.enabled = true;
    for(NSNumber* code in codes) cheat.codes.push_back((uint32_t)code.unsignedIntValue);
    std::lock_guard<std::mutex> lock(_stateMutex);
    _nds->AddCheat(cheat);
}

- (void)enableCheat:(NSString *)name enabled:(BOOL)enabled {
    std::lock_guard<std::mutex> lock(_stateMutex);
    std::string n = name.UTF8String;
    for(auto& cheat : _nds->cheats) {
        if(cheat.name == n) { cheat.enabled = enabled; break; }
    }
}

- (void)clearCheats {
    std::lock_guard<std::mutex> lock(_stateMutex);
    _nds->cheats.clear();
}

- (NSInteger)screenWidth  { return 256; }
- (NSInteger)screenHeight { return 192; }

@end
