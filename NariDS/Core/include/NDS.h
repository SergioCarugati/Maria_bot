#pragma once
#include "Types.h"
#include "ARM.h"
#include "Memory.h"
#include "GPU.h"
#include "SPU.h"
#include <string>
#include <vector>
#include <functional>

// Timer
struct Timer {
    u16 counter;
    u16 reload;
    u16 control;
    bool enabled;
    bool countUp;
    bool irqEnabled;
    int prescaler;
    int cycles;
};

// DMA channel
struct DMAChannel {
    u32 srcAddr, dstAddr, count;
    u16 control;
    bool enabled;
    u8   repeat;
    u8   timing;
    bool irqEnabled;
    u32  curSrc, curDst, curCount;
};

// SPI devices
enum SPIDevice { SPI_NONE=0, SPI_POWERMAN=1, SPI_FIRMWARE=2, SPI_TOUCHSCREEN=3 };

// Cartridge interface
struct NDSCart {
    u32 romCommand[2];
    u8  romReply[8];
    int replyPos;
    bool encrypted;
    u32 key1[0x412];
    u8  spiData;
    u8  spiControl;
};

class NDS {
public:
    ARM* arm9;
    ARM* arm7;
    Memory* memory;
    GPU* gpu;
    SPU* spu;

    // Timers
    Timer timers9[4], timers7[4];

    // DMA
    DMAChannel dma9[4], dma7[4];

    // Interrupts
    u32 IME9, IE9, IF9;
    u32 IME7, IE7, IF7;

    // IPC
    u16 IPCSYNC9, IPCSYNC7;
    u32 IPCFIFO9, IPCFIFO7;
    std::vector<u32> ipcFIFO9to7, ipcFIFO7to9;
    u16 IPCFIFOCNT9, IPCFIFOCNT7;

    // Cartridge
    NDSCart cart;
    u32 ROMCTRL;
    u32 AUXSPICNT, AUXSPIDATA;

    // SPI
    u16 SPICNT;
    u16 SPIDATA;
    SPIDevice spiDevice;
    int spiCmdLen;
    u8  spiCmd[4];
    bool touchPressed;
    u16 touchX, touchY;

    // Input
    u16 KEYINPUT;    // ARM9 input
    u16 EXTKEYIN;    // ARM7 additional keys

    // RTC (simplified)
    u8 rtcStat;
    u8 rtcData[7];

    // System
    u32 POWCNT1;

    // Cycle tracking
    u64 masterCycles;
    u64 nextLineTime;
    u64 nextScanline;
    int currentScanline;
    bool running;
    bool frameReady;

    // Frame callback
    std::function<void()> frameCallback;
    std::function<void(const s16*, int)> audioCallback;

    NDS();
    ~NDS();

    bool LoadROM(const std::string& path);
    bool LoadROM(const u8* data, size_t size);
    void Reset();
    void Run(int cycles);
    void RunFrame();

    // Interrupt handling
    void RequestIRQ9(u32 bit);
    void RequestIRQ7(u32 bit);
    void CheckIRQs();

    // DMA
    void TriggerDMA9(int timing);
    void TriggerDMA7(int timing);
    void RunDMAChannel9(int ch);
    void RunDMAChannel7(int ch);

    // Timers
    void StepTimers9(int cycles);
    void StepTimers7(int cycles);
    void CheckTimerCascade9(int ch);
    void CheckTimerCascade7(int ch);

    // Cartridge
    void CartWriteCommand(u32 lo, u32 hi);
    void CartExecCommand();
    u32  CartReadReply();

    // IPC
    void IPCSyncWrite9(u16 val);
    void IPCSyncWrite7(u16 val);
    void IPCFIFOSend9(u32 val);
    void IPCFIFOSend7(u32 val);
    u32  IPCFIFORecv9();
    u32  IPCFIFORecv7();

    // Input
    void SetButtonState(u32 buttons, bool pressed);
    void SetTouchPos(u16 x, u16 y, bool pressed);

    // Save states
    bool SaveState(const std::string& path);
    bool LoadState(const std::string& path);
    std::vector<u8> SaveStateToMemory();
    bool LoadStateFromMemory(const std::vector<u8>& data);

    // Cheats
    struct CheatCode {
        std::string name;
        bool enabled;
        std::vector<u32> codes;  // Action Replay format
    };
    std::vector<CheatCode> cheats;
    void AddCheat(const CheatCode& cheat);
    void ApplyCheats();
    void ApplyActionReplay(const CheatCode& cheat);

    // Callbacks
    void SetFrameCallback(std::function<void()> cb) { frameCallback = cb; }
    void SetAudioCallback(std::function<void(const s16*, int)> cb);

    // IO register access (called by Memory)
    u8  IORead8_9(u32 addr);
    u16 IORead16_9(u32 addr);
    u32 IORead32_9(u32 addr);
    void IOWrite8_9(u32 addr, u8 val);
    void IOWrite16_9(u32 addr, u16 val);
    void IOWrite32_9(u32 addr, u32 val);

    u8  IORead8_7(u32 addr);
    u16 IORead16_7(u32 addr);
    u32 IORead32_7(u32 addr);
    void IOWrite8_7(u32 addr, u8 val);
    void IOWrite16_7(u32 addr, u16 val);
    void IOWrite32_7(u32 addr, u32 val);

    // IRQ bits
    enum IRQ {
        IRQ_VBLANK      = 0,
        IRQ_HBLANK      = 1,
        IRQ_VCOUNT      = 2,
        IRQ_TIMER0      = 3,
        IRQ_TIMER1      = 4,
        IRQ_TIMER2      = 5,
        IRQ_TIMER3      = 6,
        IRQ_SERIAL      = 7,
        IRQ_DMA0        = 8,
        IRQ_DMA1        = 9,
        IRQ_DMA2        = 10,
        IRQ_DMA3        = 11,
        IRQ_KEYPAD      = 12,
        IRQ_CART        = 13,
        IRQ_IPC_SYNC    = 16,
        IRQ_IPC_SEND    = 17,
        IRQ_IPC_RECV    = 18,
        IRQ_CART_XFER   = 19,
        IRQ_CART_IREQ   = 20,
        IRQ_GEOMETRY    = 21,
        IRQ_SCREENS     = 22,
        IRQ_SPI         = 23,
        IRQ_WIFI        = 24,
    };

private:
    void InitHLEBIOS();
    void InitFirmware();
    u8 firmware[0x40000];  // 256KB firmware
};
