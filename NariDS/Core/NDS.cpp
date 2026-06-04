#include "include/NDS.h"
#include <cstring>
#include <fstream>
#include <algorithm>
#include <ctime>

NDS::NDS() {
    memory = new Memory(this);
    arm9 = new ARM(this, true);
    arm7 = new ARM(this, false);
    gpu = new GPU(this);
    spu = new SPU(this);
    memset(firmware, 0, sizeof(firmware));
    Reset();
}

NDS::~NDS() {
    delete arm9;
    delete arm7;
    delete memory;
    delete gpu;
    delete spu;
}

void NDS::Reset() {
    arm9->Reset();
    arm7->Reset();
    memory->Reset();
    gpu->Reset();
    spu->Reset();

    // Clear timers
    memset(timers9, 0, sizeof(timers9));
    memset(timers7, 0, sizeof(timers7));
    memset(dma9, 0, sizeof(dma9));
    memset(dma7, 0, sizeof(dma7));

    IME9 = IE9 = IF9 = 0;
    IME7 = IE7 = IF7 = 0;

    IPCSYNC9 = IPCSYNC7 = 0;
    IPCFIFOCNT9 = IPCFIFOCNT7 = 0;
    ipcFIFO9to7.clear();
    ipcFIFO7to9.clear();

    KEYINPUT = 0x03FF;   // All buttons released
    EXTKEYIN = 0x007F;

    ROMCTRL = 0;
    AUXSPICNT = AUXSPIDATA = 0;
    SPICNT = SPIDATA = 0;
    spiDevice = SPI_NONE;
    touchPressed = false;
    touchX = touchY = 0;

    masterCycles = 0;
    currentScanline = 0;
    running = false;
    frameReady = false;

    InitHLEBIOS();
}

bool NDS::LoadROM(const std::string& path) {
    if(!memory->LoadROM(path)) return false;
    InitAfterLoad();
    return true;
}

bool NDS::LoadROM(const u8* data, size_t size) {
    if(!memory->LoadROM(data, size)) return false;
    InitAfterLoad();
    return true;
}

void NDS::InitAfterLoad() {
    Reset();
    auto& rom = memory->rom;
    if(rom.size() < 0x200) return;

    // Load ARM9 code
    u32 arm9Entry  = *(u32*)&rom[0x24];
    u32 arm9RAM    = *(u32*)&rom[0x28];
    u32 arm9Size   = *(u32*)&rom[0x2C];
    u32 arm9Offset = *(u32*)&rom[0x20];

    if(arm9Size && arm9Offset + arm9Size <= rom.size()) {
        for(u32 i = 0; i < arm9Size; i++) {
            memory->ARM9_Write8(arm9RAM + i, rom[arm9Offset + i]);
        }
    }

    // Load ARM7 code
    u32 arm7Entry  = *(u32*)&rom[0x34];
    u32 arm7RAM    = *(u32*)&rom[0x38];
    u32 arm7Size   = *(u32*)&rom[0x3C];
    u32 arm7Offset = *(u32*)&rom[0x30];

    if(arm7Size && arm7Offset + arm7Size <= rom.size()) {
        for(u32 i = 0; i < arm7Size; i++) {
            memory->ARM7_Write8(arm7RAM + i, rom[arm7Offset + i]);
        }
    }

    // Set up CPUs to start at entry points
    arm9->CPSR = 0x1F;  // System mode
    arm9->R[15] = arm9Entry + 4;  // PC pipeline
    arm9->R[13] = 0x027FF000;     // Stack pointer

    arm7->CPSR = 0x1F;
    arm7->R[15] = arm7Entry + 4;
    arm7->R[13] = 0x0380FD80;     // Stack pointer

    // Set VRAM to sensible defaults
    memory->VRAMCNT_A = 0x81;  // Bank A -> BG-A slot 0
    memory->VRAMCNT_B = 0x82;  // Bank B -> BG-A slot 1
    memory->VRAMCNT_C = 0x84;  // Bank C -> BG-B slot 0
    memory->VRAMCNT_D = 0x83;  // Bank D -> OBJ-A
    memory->UpdateVRAMMapping();

    // Initialize GPU
    gpu->engineA.bgVRAM  = memory->VRAM_BGA[0] ? memory->VRAM_BGA[0] : memory->VRAM_A;
    gpu->engineA.objVRAM = memory->VRAM_OBJ_A[0] ? memory->VRAM_OBJ_A[0] : memory->VRAM_B;
    gpu->engineA.paletteRAM = memory->palette;
    gpu->engineA.oamRAM     = memory->OAM;

    gpu->engineB.bgVRAM  = memory->VRAM_BGB[0] ? memory->VRAM_BGB[0] : memory->VRAM_C;
    gpu->engineB.objVRAM = memory->VRAM_OBJ_B[0] ? memory->VRAM_OBJ_B[0] : memory->VRAM_D;
    gpu->engineB.paletteRAM = memory->palette + 0x400;
    gpu->engineB.oamRAM     = memory->OAM + 0x400;

    running = true;
}

void NDS::Run(int cycles) {
    for(int i = 0; i < cycles; i++) {
        arm9->Step();
        arm9->Step();  // ARM9 runs at 2x speed relative to ARM7
        arm7->Step();

        StepTimers9(2);
        StepTimers7(1);
        spu->Step(1);
        CheckIRQs();
    }
}

void NDS::RunFrame() {
    frameReady = false;

    // NDS runs at 60fps
    // Each frame = 263 scanlines * 355 dots * (33.5MHz / ~5592405)
    int cyclesPerLine = 560;  // Approximate
    int totalLines = 263;

    for(int line = 0; line < totalLines; line++) {
        currentScanline = line;

        // Run CPUs for this scanline
        Run(cyclesPerLine);

        // GPU step
        gpu->currentLine = line;
        if(line < 192) {
            gpu->engineA.RenderLine(line);
            gpu->engineB.RenderLine(line);
        }

        // H-blank at end of visible area
        if(line < 192) {
            gpu->DISPSTAT |= 2;  // HBLANK flag
            if(gpu->hblankIRQ) {
                RequestIRQ9(IRQ_HBLANK);
                RequestIRQ7(IRQ_HBLANK);
            }
            TriggerDMA9(2);  // HBlank DMA
            TriggerDMA7(2);
        }

        // VBlank at line 192
        if(line == 192) {
            gpu->DISPSTAT |= 1;  // VBLANK flag
            if(gpu->vblankIRQ) {
                RequestIRQ9(IRQ_VBLANK);
                RequestIRQ7(IRQ_VBLANK);
            }
            TriggerDMA9(1);  // VBlank DMA
            TriggerDMA7(1);

            // Copy rendered data to output
            gpu->UpdateScreenPointers();

            // Apply cheats
            ApplyCheats();

            frameReady = true;
            if(frameCallback) frameCallback();
        }

        if(line == 0) {
            gpu->DISPSTAT &= ~1;  // Clear VBLANK
            // Resume halted CPUs
            arm9->halted = false;
            arm7->halted = false;
        }
    }
}

void NDS::CheckIRQs() {
    if(IME9 && (IE9 & IF9)) {
        arm9->irqPending = true;
        arm9->halted = false;
    }
    if(IME7 && (IE7 & IF7)) {
        arm7->irqPending = true;
        arm7->halted = false;
    }
}

void NDS::RequestIRQ9(u32 bit) {
    IF9 |= (1 << bit);
    CheckIRQs();
}

void NDS::RequestIRQ7(u32 bit) {
    IF7 |= (1 << bit);
    CheckIRQs();
}

void NDS::StepTimers9(int cyc) {
    static const int prescalers[] = {1, 64, 256, 1024};
    for(int i = 0; i < 4; i++) {
        Timer& t = timers9[i];
        if(!(t.control & 0x80)) continue;
        if(t.countUp && i > 0) continue;  // Handled by overflow of previous

        t.cycles += cyc;
        int ps = prescalers[t.control & 3];
        while(t.cycles >= ps) {
            t.cycles -= ps;
            t.counter++;
            if(t.counter == 0) {
                t.counter = t.reload;
                if(t.control & 0x40) RequestIRQ9(IRQ_TIMER0 + i);
                if(i < 3 && (timers9[i+1].control & 0x84) == 0x84)
                    CheckTimerCascade9(i+1);
            }
        }
    }
}

void NDS::CheckTimerCascade9(int ch) {
    Timer& t = timers9[ch];
    t.counter++;
    if(t.counter == 0) {
        t.counter = t.reload;
        if(t.control & 0x40) RequestIRQ9(IRQ_TIMER0 + ch);
        if(ch < 3 && (timers9[ch+1].control & 0x84) == 0x84)
            CheckTimerCascade9(ch+1);
    }
}

void NDS::StepTimers7(int cyc) {
    static const int prescalers[] = {1, 64, 256, 1024};
    for(int i = 0; i < 4; i++) {
        Timer& t = timers7[i];
        if(!(t.control & 0x80)) continue;
        if(t.countUp && i > 0) continue;

        t.cycles += cyc;
        int ps = prescalers[t.control & 3];
        while(t.cycles >= ps) {
            t.cycles -= ps;
            t.counter++;
            if(t.counter == 0) {
                t.counter = t.reload;
                if(t.control & 0x40) RequestIRQ7(IRQ_TIMER0 + i);
                if(i < 3 && (timers7[i+1].control & 0x84) == 0x84)
                    CheckTimerCascade7(i+1);
            }
        }
    }
}

void NDS::CheckTimerCascade7(int ch) {
    Timer& t = timers7[ch];
    t.counter++;
    if(t.counter == 0) {
        t.counter = t.reload;
        if(t.control & 0x40) RequestIRQ7(IRQ_TIMER0 + ch);
    }
}

void NDS::TriggerDMA9(int timing) {
    for(int i = 0; i < 4; i++) {
        DMAChannel& d = dma9[i];
        if((d.control & 0x8000) && ((d.control >> 12) & 3) == timing) {
            RunDMAChannel9(i);
        }
    }
}

void NDS::TriggerDMA7(int timing) {
    for(int i = 0; i < 4; i++) {
        DMAChannel& d = dma7[i];
        if((d.control & 0x8000) && ((d.control >> 12) & 3) == timing) {
            RunDMAChannel7(i);
        }
    }
}

void NDS::RunDMAChannel9(int ch) {
    DMAChannel& d = dma9[ch];
    bool word = (d.control >> 10) & 1;
    int srcAdj = (d.control >> 7) & 3;
    int dstAdj = (d.control >> 5) & 3;
    int stride = word ? 4 : 2;
    u32 count = d.curCount ? d.curCount : 0x200000;

    for(u32 i = 0; i < count; i++) {
        if(word) memory->ARM9_Write32(d.curDst, memory->ARM9_Read32(d.curSrc));
        else     memory->ARM9_Write16(d.curDst, memory->ARM9_Read16(d.curSrc));

        if(srcAdj == 0) d.curSrc += stride;
        else if(srcAdj == 1) d.curSrc -= stride;

        if(dstAdj == 0) d.curDst += stride;
        else if(dstAdj == 1) d.curDst -= stride;
        else if(dstAdj == 3) d.curDst += stride;  // Increment/Reload
    }

    if(!(d.control & 0x0200)) d.control &= ~0x8000;  // Clear enable if not repeat
    else { d.curCount = d.count; d.curDst = d.dstAddr; }

    if(d.control & 0x4000) RequestIRQ9(IRQ_DMA0 + ch);
}

void NDS::RunDMAChannel7(int ch) {
    DMAChannel& d = dma7[ch];
    bool word = (d.control >> 10) & 1;
    int srcAdj = (d.control >> 7) & 3;
    int dstAdj = (d.control >> 5) & 3;
    int stride = word ? 4 : 2;
    u32 count = d.curCount ? d.curCount : 0x4000;

    for(u32 i = 0; i < count; i++) {
        if(word) memory->ARM7_Write32(d.curDst, memory->ARM7_Read32(d.curSrc));
        else     memory->ARM7_Write16(d.curDst, memory->ARM7_Read16(d.curSrc));

        if(srcAdj == 0) d.curSrc += stride;
        else if(srcAdj == 1) d.curSrc -= stride;
        if(dstAdj == 0) d.curDst += stride;
        else if(dstAdj == 1) d.curDst -= stride;
    }

    if(!(d.control & 0x0200)) d.control &= ~0x8000;
    if(d.control & 0x4000) RequestIRQ7(IRQ_DMA0 + ch);
}

void NDS::SetButtonState(u32 buttons, bool pressed) {
    if(pressed) KEYINPUT &= ~buttons;
    else        KEYINPUT |= buttons;
}

void NDS::SetTouchPos(u16 x, u16 y, bool pressed) {
    touchPressed = pressed;
    touchX = x & 0xFFF;
    touchY = y & 0xFFF;
    if(!pressed) {
        EXTKEYIN |= (1 << 6);   // Pen up
    } else {
        EXTKEYIN &= ~(1 << 6);  // Pen down
    }
}

// IPC
void NDS::IPCSyncWrite9(u16 val) {
    IPCSYNC9 = (IPCSYNC9 & 0x000F) | (val & 0x4F00);
    IPCSYNC7 = (IPCSYNC7 & 0xF00) | ((val >> 8) & 0xF);
    if(val & 0x2000) RequestIRQ7(IRQ_IPC_SYNC);
}

void NDS::IPCSyncWrite7(u16 val) {
    IPCSYNC7 = (IPCSYNC7 & 0x000F) | (val & 0x4F00);
    IPCSYNC9 = (IPCSYNC9 & 0xF00) | ((val >> 8) & 0xF);
    if(val & 0x2000) RequestIRQ9(IRQ_IPC_SYNC);
}

void NDS::IPCFIFOSend9(u32 val) {
    if(ipcFIFO9to7.size() < 16) {
        ipcFIFO9to7.push_back(val);
        if(ipcFIFO9to7.size() == 1 && (IPCFIFOCNT7 & 0x0400))
            RequestIRQ7(IRQ_IPC_RECV);
    }
}

void NDS::IPCFIFOSend7(u32 val) {
    if(ipcFIFO7to9.size() < 16) {
        ipcFIFO7to9.push_back(val);
        if(ipcFIFO7to9.size() == 1 && (IPCFIFOCNT9 & 0x0400))
            RequestIRQ9(IRQ_IPC_RECV);
    }
}

u32 NDS::IPCFIFORecv9() {
    if(ipcFIFO7to9.empty()) return 0;
    u32 val = ipcFIFO7to9.front();
    ipcFIFO7to9.erase(ipcFIFO7to9.begin());
    return val;
}

u32 NDS::IPCFIFORecv7() {
    if(ipcFIFO9to7.empty()) return 0;
    u32 val = ipcFIFO9to7.front();
    ipcFIFO9to7.erase(ipcFIFO9to7.begin());
    return val;
}

// IO Registers - ARM9
u8 NDS::IORead8_9(u32 addr) { return (u8)IORead16_9(addr & ~1) >> ((addr & 1) * 8); }
u32 NDS::IORead32_9(u32 addr) { return IORead16_9(addr) | ((u32)IORead16_9(addr+2) << 16); }
void NDS::IOWrite8_9(u32 addr, u8 val) {
    u16 cur = IORead16_9(addr & ~1);
    if(addr & 1) IOWrite16_9(addr & ~1, (cur & 0x00FF) | ((u16)val << 8));
    else         IOWrite16_9(addr & ~1, (cur & 0xFF00) | val);
}
void NDS::IOWrite32_9(u32 addr, u32 val) {
    IOWrite16_9(addr, val & 0xFFFF);
    IOWrite16_9(addr+2, val >> 16);
}

u16 NDS::IORead16_9(u32 addr) {
    addr &= 0xFFFFFFFE;
    // GPU registers
    if(addr < 0x04000060 || (addr >= 0x04001000 && addr < 0x04001060)) {
        bool engineB = (addr >= 0x04001000);
        return engineB ? gpu->engineB.ReadReg16(addr) : gpu->engineA.ReadReg16(addr);
    }
    switch(addr) {
        case 0x04000004: return gpu->DISPSTAT;
        case 0x04000006: return gpu->currentLine;
        case 0x04000060: return gpu->engineA.MASTERBRIGHT;
        case 0x04000304: return gpu->POWCNT;

        // Timers
        case 0x04000100: return timers9[0].counter;
        case 0x04000102: return timers9[0].control;
        case 0x04000104: return timers9[1].counter;
        case 0x04000106: return timers9[1].control;
        case 0x04000108: return timers9[2].counter;
        case 0x0400010A: return timers9[2].control;
        case 0x0400010C: return timers9[3].counter;
        case 0x0400010E: return timers9[3].control;

        // Input
        case 0x04000130: return KEYINPUT;
        case 0x04000132: return 0;  // KEYCNT

        // IPC
        case 0x04000180: return IPCSYNC9;
        case 0x04000184: return IPCFIFOCNT9 | (ipcFIFO7to9.empty() ? 1 : 0) | (ipcFIFO7to9.size()>=16 ? 2 : 0);

        // Interrupts
        case 0x04000208: return IME9;
        case 0x04000210: return IE9 & 0xFFFF;
        case 0x04000212: return IE9 >> 16;
        case 0x04000214: return IF9 & 0xFFFF;
        case 0x04000216: return IF9 >> 16;

        // Cartridge
        case 0x040001A0: return AUXSPICNT;
        case 0x040001A4: return ROMCTRL & 0xFFFF;
        case 0x040001A6: return ROMCTRL >> 16;

        // DMA
        case 0x040000B0: return dma9[0].srcAddr & 0xFFFF;
        case 0x040000B8: return dma9[0].count;
        case 0x040000BA: return dma9[0].control;

        // VRAM control
        case 0x04000240: return memory->VRAMCNT_A | (memory->VRAMCNT_B << 8);
        case 0x04000242: return memory->VRAMCNT_C | (memory->VRAMCNT_D << 8);
        case 0x04000244: return memory->VRAMCNT_E | (memory->VRAMCNT_F << 8);
        case 0x04000246: return memory->VRAMCNT_G | (memory->WRAMCNT << 8);

        // Math
        case 0x04000280: return 0;  // DIVCNT
        case 0x04000290: case 0x04000292: return 0;  // DIV_NUMER
        case 0x04000298: case 0x0400029A: return 0;  // DIV_DENOM
        case 0x040002A0: case 0x040002A2: return 0;  // DIV_RESULT

        default:
            // GPU extended
            if(addr >= 0x04000060 && addr < 0x040000A0)
                return gpu->ReadReg16(addr);
    }
    return 0;
}

void NDS::IOWrite16_9(u32 addr, u16 val) {
    addr &= 0xFFFFFFFE;
    // GPU
    if(addr < 0x04000060 || (addr >= 0x04001000 && addr < 0x04001060)) {
        bool engineB = (addr >= 0x04001000);
        if(engineB) gpu->engineB.WriteReg16(addr, val);
        else gpu->engineA.WriteReg16(addr, val);
        return;
    }
    switch(addr) {
        case 0x04000004: gpu->DISPSTAT = (gpu->DISPSTAT & 7) | (val & ~7); break;
        case 0x04000060: gpu->engineA.MASTERBRIGHT = val; break;
        case 0x04001060: gpu->engineB.MASTERBRIGHT = val; break;
        case 0x04000304: gpu->POWCNT = val; break;

        // Timers
        case 0x04000100: timers9[0].reload = val; break;
        case 0x04000102: timers9[0].control = val; if(val&0x80) {timers9[0].counter=timers9[0].reload; timers9[0].cycles=0;} break;
        case 0x04000104: timers9[1].reload = val; break;
        case 0x04000106: timers9[1].control = val; if(val&0x80) {timers9[1].counter=timers9[1].reload; timers9[1].cycles=0;} break;
        case 0x04000108: timers9[2].reload = val; break;
        case 0x0400010A: timers9[2].control = val; if(val&0x80) {timers9[2].counter=timers9[2].reload; timers9[2].cycles=0;} break;
        case 0x0400010C: timers9[3].reload = val; break;
        case 0x0400010E: timers9[3].control = val; if(val&0x80) {timers9[3].counter=timers9[3].reload; timers9[3].cycles=0;} break;

        // DMA
        case 0x040000BA: dma9[0].control = val; if(val&0x8000) { dma9[0].curSrc=dma9[0].srcAddr; dma9[0].curDst=dma9[0].dstAddr; dma9[0].curCount=dma9[0].count; if(!((val>>12)&3)) RunDMAChannel9(0); } break;
        case 0x040000C6: dma9[1].control = val; if(val&0x8000) { dma9[1].curSrc=dma9[1].srcAddr; dma9[1].curDst=dma9[1].dstAddr; dma9[1].curCount=dma9[1].count; if(!((val>>12)&3)) RunDMAChannel9(1); } break;
        case 0x040000D2: dma9[2].control = val; if(val&0x8000) { dma9[2].curSrc=dma9[2].srcAddr; dma9[2].curDst=dma9[2].dstAddr; dma9[2].curCount=dma9[2].count; if(!((val>>12)&3)) RunDMAChannel9(2); } break;
        case 0x040000DE: dma9[3].control = val; if(val&0x8000) { dma9[3].curSrc=dma9[3].srcAddr; dma9[3].curDst=dma9[3].dstAddr; dma9[3].curCount=dma9[3].count; if(!((val>>12)&3)) RunDMAChannel9(3); } break;

        // IPC
        case 0x04000180: IPCSyncWrite9(val); break;
        case 0x04000184: IPCFIFOCNT9 = val; break;

        // Interrupts
        case 0x04000208: IME9 = val & 1; break;
        case 0x04000210: IE9 = (IE9 & 0xFFFF0000) | val; break;
        case 0x04000212: IE9 = (IE9 & 0x0000FFFF) | ((u32)val << 16); break;
        case 0x04000214: IF9 &= ~val; break;
        case 0x04000216: IF9 &= ~((u32)val << 16); break;

        // VRAM control
        case 0x04000240:
            memory->VRAMCNT_A = val & 0xFF;
            memory->VRAMCNT_B = (val >> 8) & 0xFF;
            memory->UpdateVRAMMapping();
            break;
        case 0x04000242:
            memory->VRAMCNT_C = val & 0xFF;
            memory->VRAMCNT_D = (val >> 8) & 0xFF;
            memory->UpdateVRAMMapping();
            break;
        case 0x04000244:
            memory->VRAMCNT_E = val & 0xFF;
            memory->VRAMCNT_F = (val >> 8) & 0xFF;
            memory->UpdateVRAMMapping();
            break;
        case 0x04000246:
            memory->VRAMCNT_G = val & 0xFF;
            memory->WRAMCNT = (val >> 8) & 0xFF;
            break;

        // GPU 3D
        case 0x04000060: case 0x04000320: case 0x04000330:
            gpu->WriteReg16(addr, val); break;

        // Cartridge
        case 0x040001A0: AUXSPICNT = val; break;
        case 0x040001A4: ROMCTRL = (ROMCTRL & 0xFFFF0000) | val; break;
        case 0x040001A6: ROMCTRL = (ROMCTRL & 0x0000FFFF) | ((u32)val << 16); break;
    }
}

// ARM7 IO registers (simplified)
u8  NDS::IORead8_7(u32 addr)  { return (u8)IORead16_7(addr & ~1) >> ((addr & 1) * 8); }
u32 NDS::IORead32_7(u32 addr) { return IORead16_7(addr) | ((u32)IORead16_7(addr+2) << 16); }
void NDS::IOWrite8_7(u32 addr, u8 val) {
    u16 cur = IORead16_7(addr & ~1);
    if(addr & 1) IOWrite16_7(addr & ~1, (cur & 0x00FF) | ((u16)val << 8));
    else         IOWrite16_7(addr & ~1, (cur & 0xFF00) | val);
}
void NDS::IOWrite32_7(u32 addr, u32 val) {
    IOWrite16_7(addr, val & 0xFFFF);
    IOWrite16_7(addr+2, val >> 16);
}

u16 NDS::IORead16_7(u32 addr) {
    addr &= 0xFFFFFFFE;
    switch(addr) {
        case 0x04000004: return gpu->DISPSTAT;
        case 0x04000006: return gpu->currentLine;
        case 0x04000100: return timers7[0].counter;
        case 0x04000102: return timers7[0].control;
        case 0x04000130: return KEYINPUT;
        case 0x04000136: return EXTKEYIN;
        case 0x04000138: return 0;  // RTC
        case 0x04000180: return IPCSYNC7;
        case 0x04000184: return IPCFIFOCNT7 | (ipcFIFO9to7.empty() ? 1 : 0);
        case 0x040001C0: return SPICNT;
        case 0x040001C2: return SPIDATA;
        case 0x04000208: return IME7;
        case 0x04000210: return IE7 & 0xFFFF;
        case 0x04000212: return IE7 >> 16;
        case 0x04000214: return IF7 & 0xFFFF;
        case 0x04000216: return IF7 >> 16;
        case 0x04000240: return memory->VRAMSTAT;
        case 0x04000241: return memory->WRAMCNT;
        // SPU
        default:
            if(addr >= 0x04000400 && addr < 0x04000500)
                return spu->ReadReg16(addr);
            if(addr == 0x04000500) return spu->SOUNDCNT;
            if(addr == 0x04000504) return spu->SOUNDBIAS;
    }
    return 0;
}

void NDS::IOWrite16_7(u32 addr, u16 val) {
    addr &= 0xFFFFFFFE;
    switch(addr) {
        case 0x04000004: gpu->DISPSTAT = val; break;
        case 0x04000100: timers7[0].reload = val; break;
        case 0x04000102: timers7[0].control = val; break;
        case 0x04000108: timers7[2].reload = val; break;
        case 0x0400010A: timers7[2].control = val; break;
        case 0x04000180: IPCSyncWrite7(val); break;
        case 0x04000184: IPCFIFOCNT7 = val; break;
        case 0x040001C0: SPICNT = val; break;
        case 0x040001C2:
            SPIDATA = val;
            // Handle SPI touch screen
            if((SPICNT & 0x0300) == 0x0200) {  // Touch screen
                u8 cmd = val & 0xFF;
                if(cmd & 0x80) {
                    u8 ch = (cmd >> 4) & 7;
                    u16 result = 0;
                    if(touchPressed) {
                        if(ch == 1) result = touchY << 3;   // Y
                        else if(ch == 5) result = touchX << 3;  // X
                        else if(ch == 6) result = 0xFFF;    // Battery (high = ok)
                    }
                    SPIDATA = (result >> 5) & 0xFF;
                }
            }
            break;
        case 0x04000208: IME7 = val & 1; break;
        case 0x04000210: IE7 = (IE7 & 0xFFFF0000) | val; break;
        case 0x04000212: IE7 = (IE7 & 0x0000FFFF) | ((u32)val << 16); break;
        case 0x04000214: IF7 &= ~val; break;
        case 0x04000216: IF7 &= ~((u32)val << 16); break;
        default:
            if(addr >= 0x04000400 && addr < 0x04000500)
                spu->WriteReg16(addr, val);
            else if(addr == 0x04000500) spu->SOUNDCNT = val;
    }
}

// Cheats (Action Replay)
void NDS::AddCheat(const CheatCode& cheat) {
    cheats.push_back(cheat);
}

void NDS::ApplyCheats() {
    for(auto& cheat : cheats) {
        if(cheat.enabled) ApplyActionReplay(cheat);
    }
}

void NDS::ApplyActionReplay(const CheatCode& cheat) {
    for(size_t i = 0; i + 1 < cheat.codes.size(); i += 2) {
        u32 code = cheat.codes[i];
        u32 value = cheat.codes[i+1];
        u8 type = code >> 28;
        u32 addr = code & 0x0FFFFFFF;

        switch(type) {
            case 0x0: // 32-bit write
                memory->ARM9_Write32(0x02000000 | addr, value);
                break;
            case 0x1: // 16-bit write
                memory->ARM9_Write16(0x02000000 | addr, value & 0xFFFF);
                break;
            case 0x2: // 8-bit write
                memory->ARM9_Write8(0x02000000 | addr, value & 0xFF);
                break;
            case 0x3: // 32-bit if equal
                if(memory->ARM9_Read32(0x02000000 | addr) == value) i += 2;
                break;
            case 0x4: // 32-bit if not equal
                if(memory->ARM9_Read32(0x02000000 | addr) != value) i += 2;
                break;
            case 0x5: // Copy memory
                { u32 dst = value;
                  u32 count = (code & 0x0FFFFF) * 4;
                  for(u32 j = 0; j < count; j++)
                      memory->ARM9_Write8(dst+j, memory->ARM9_Read8(addr+j));
                }
                break;
        }
    }
}

void NDS::SetAudioCallback(std::function<void(const s16*, int)> cb) {
    audioCallback = cb;
    spu->SetAudioCallback(cb);
}

// Save states
std::vector<u8> NDS::SaveStateToMemory() {
    std::vector<u8> state;
    // State format: magic, version, CPU9 regs, CPU7 regs, mainRAM, VRAM, IO regs
    auto write = [&](const void* data, size_t size) {
        const u8* p = (const u8*)data;
        state.insert(state.end(), p, p + size);
    };

    u32 magic = 0x4E445353;  // 'NDSS'
    u32 version = 1;
    write(&magic, 4);
    write(&version, 4);

    // ARM9 state
    write(arm9->R, sizeof(arm9->R));
    write(&arm9->CPSR, 4);
    write(&arm9->SPSR, 4);
    write(arm9->R_fiq, sizeof(arm9->R_fiq));
    write(arm9->R_svc, sizeof(arm9->R_svc));
    write(arm9->R_irq, sizeof(arm9->R_irq));

    // ARM7 state
    write(arm7->R, sizeof(arm7->R));
    write(&arm7->CPSR, 4);
    write(&arm7->SPSR, 4);
    write(arm7->R_fiq, sizeof(arm7->R_fiq));
    write(arm7->R_svc, sizeof(arm7->R_svc));
    write(arm7->R_irq, sizeof(arm7->R_irq));

    // Memory
    write(memory->mainRAM, MAIN_RAM_SIZE);
    write(memory->sharedWRAM, SHARED_WRAM_SIZE);
    write(memory->arm7WRAM, ARM7_WRAM_SIZE);
    write(memory->VRAM_A, VRAM_A_SIZE);
    write(memory->VRAM_B, VRAM_B_SIZE);
    write(memory->VRAM_C, VRAM_C_SIZE);
    write(memory->VRAM_D, VRAM_D_SIZE);
    write(memory->OAM, OAM_SIZE);
    write(memory->palette, PALETTE_SIZE);

    // IO state
    write(&IME9, 4); write(&IE9, 4); write(&IF9, 4);
    write(&IME7, 4); write(&IE7, 4); write(&IF7, 4);
    write(&KEYINPUT, 2); write(&EXTKEYIN, 2);
    write(timers9, sizeof(timers9));
    write(timers7, sizeof(timers7));

    return state;
}

bool NDS::LoadStateFromMemory(const std::vector<u8>& data) {
    if(data.size() < 8) return false;
    size_t pos = 0;
    auto read = [&](void* dst, size_t size) -> bool {
        if(pos + size > data.size()) return false;
        memcpy(dst, &data[pos], size);
        pos += size;
        return true;
    };

    u32 magic, version;
    if(!read(&magic, 4) || !read(&version, 4)) return false;
    if(magic != 0x4E445353 || version != 1) return false;

    read(arm9->R, sizeof(arm9->R));
    read(&arm9->CPSR, 4); read(&arm9->SPSR, 4);
    read(arm9->R_fiq, sizeof(arm9->R_fiq));
    read(arm9->R_svc, sizeof(arm9->R_svc));
    read(arm9->R_irq, sizeof(arm9->R_irq));

    read(arm7->R, sizeof(arm7->R));
    read(&arm7->CPSR, 4); read(&arm7->SPSR, 4);
    read(arm7->R_fiq, sizeof(arm7->R_fiq));
    read(arm7->R_svc, sizeof(arm7->R_svc));
    read(arm7->R_irq, sizeof(arm7->R_irq));

    read(memory->mainRAM, MAIN_RAM_SIZE);
    read(memory->sharedWRAM, SHARED_WRAM_SIZE);
    read(memory->arm7WRAM, ARM7_WRAM_SIZE);
    read(memory->VRAM_A, VRAM_A_SIZE);
    read(memory->VRAM_B, VRAM_B_SIZE);
    read(memory->VRAM_C, VRAM_C_SIZE);
    read(memory->VRAM_D, VRAM_D_SIZE);
    read(memory->OAM, OAM_SIZE);
    read(memory->palette, PALETTE_SIZE);

    read(&IME9, 4); read(&IE9, 4); read(&IF9, 4);
    read(&IME7, 4); read(&IE7, 4); read(&IF7, 4);
    read(&KEYINPUT, 2); read(&EXTKEYIN, 2);
    read(timers9, sizeof(timers9));
    read(timers7, sizeof(timers7));

    return true;
}

bool NDS::SaveState(const std::string& path) {
    auto data = SaveStateToMemory();
    std::ofstream f(path, std::ios::binary);
    if(!f) return false;
    f.write((char*)data.data(), data.size());
    return true;
}

bool NDS::LoadState(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if(!f) return false;
    std::vector<u8> data((std::istreambuf_iterator<char>(f)), {});
    return LoadStateFromMemory(data);
}

void NDS::InitHLEBIOS() {
    // ARM9 BIOS exception vectors (jump to HLE handlers)
    // Reset vector at 0xFFFF0000
    // In real HLE we just return from the exception
    // The vectors are set up to handle SWI, IRQ, FIQ

    // ARM7 BIOS at 0x00000000
    // IRQ vector: branch to [0x03FFFFFC]
    // We write a minimal handler
    u32 irqHandlerAddr = 0x00000018;
    // STR  R14, [R13, #-4]! (push LR)
    // Push flags etc then jump to [0x03FFFFF8]
    // For HLE we handle in CPU Step
}
