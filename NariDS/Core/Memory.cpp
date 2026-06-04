#include "include/Memory.h"
#include "include/NDS.h"
#include <cstring>
#include <fstream>
#include <algorithm>

Memory::Memory(NDS* nds) : nds(nds) {
    memset(mainRAM, 0, sizeof(mainRAM));
    memset(sharedWRAM, 0, sizeof(sharedWRAM));
    memset(arm7WRAM, 0, sizeof(arm7WRAM));
    memset(VRAM_A, 0, sizeof(VRAM_A));
    memset(VRAM_B, 0, sizeof(VRAM_B));
    memset(VRAM_C, 0, sizeof(VRAM_C));
    memset(VRAM_D, 0, sizeof(VRAM_D));
    memset(VRAM_E, 0, sizeof(VRAM_E));
    memset(VRAM_F, 0, sizeof(VRAM_F));
    memset(VRAM_G, 0, sizeof(VRAM_G));
    memset(VRAM_H, 0, sizeof(VRAM_H));
    memset(VRAM_I, 0, sizeof(VRAM_I));
    memset(OAM, 0, sizeof(OAM));
    memset(palette, 0, sizeof(palette));
    memset(BIOS9, 0, sizeof(BIOS9));
    memset(BIOS7, 0, sizeof(BIOS7));
    memset(VRAM_BGA, 0, sizeof(VRAM_BGA));
    memset(VRAM_OBJ_A, 0, sizeof(VRAM_OBJ_A));
    memset(VRAM_BGB, 0, sizeof(VRAM_BGB));
    memset(VRAM_OBJ_B, 0, sizeof(VRAM_OBJ_B));
    memset(VRAM_LCDC, 0, sizeof(VRAM_LCDC));
    WRAMCNT = 0;
    romMask = 0;
}

void Memory::Reset() {
    memset(mainRAM, 0, sizeof(mainRAM));
    memset(sharedWRAM, 0, sizeof(sharedWRAM));
    WRAMCNT = 0;
    UpdateVRAMMapping();
}

bool Memory::LoadROM(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if(!f) return false;
    f.seekg(0, std::ios::end);
    size_t sz = f.tellg();
    f.seekg(0);
    rom.resize(sz);
    f.read((char*)rom.data(), sz);

    // Calculate mask
    romMask = 1;
    while(romMask < sz) romMask <<= 1;
    romMask--;

    return true;
}

bool Memory::LoadROM(const u8* data, size_t size) {
    rom.resize(size);
    memcpy(rom.data(), data, size);
    romMask = 1;
    while(romMask < size) romMask <<= 1;
    romMask--;
    return true;
}

// ============ ARM9 Memory Access ============

u8 Memory::ARM9_Read8(u32 addr) {
    addr &= ~0;
    // ITCM
    ARM* arm9 = nds->arm9;
    if(arm9->ITCMEnabled && !arm9->ITCMWriteOnly && addr < arm9->ITCMSize)
        return ((u8*)arm9->ITCM)[addr & (0x8000-1)];
    // DTCM
    if(arm9->DTCMEnabled && !arm9->DTCMWriteOnly &&
       addr >= arm9->DTCMBase && addr < arm9->DTCMBase + arm9->DTCMSize)
        return ((u8*)arm9->DTCM)[(addr - arm9->DTCMBase) & (0x4000-1)];

    switch(addr >> 24) {
        case 0x02: return mainRAM[addr & (MAIN_RAM_SIZE-1)];
        case 0x03:
            switch(WRAMCNT & 3) {
                case 0: return sharedWRAM[addr & (SHARED_WRAM_SIZE-1)];
                case 1: return sharedWRAM[(addr & (SHARED_WRAM_SIZE/2-1)) + SHARED_WRAM_SIZE/2];
                case 2: return sharedWRAM[addr & (SHARED_WRAM_SIZE/2-1)];
                case 3: return arm7WRAM[addr & (ARM7_WRAM_SIZE-1)];
            }
            break;
        case 0x04: return nds->IORead8_9(addr);
        case 0x05: return palette[addr & (PALETTE_SIZE-1)];
        case 0x06: { u8* p = GetVRAMPtr(addr); return p ? *p : 0; }
        case 0x07: return OAM[addr & (OAM_SIZE-1)];
        case 0x08: case 0x09:
            if(!rom.empty()) return rom[addr & romMask];
            return 0xFF;
        case 0xFF: // BIOS
            if(addr >= 0xFFFF0000) return BIOS9[(addr - 0xFFFF0000) & (BIOS9_SIZE-1)];
            break;
    }
    return 0;
}

u16 Memory::ARM9_Read16(u32 addr) {
    addr &= ~1;
    ARM* arm9 = nds->arm9;
    if(arm9->ITCMEnabled && !arm9->ITCMWriteOnly && addr < arm9->ITCMSize)
        return *(u16*)&((u8*)arm9->ITCM)[addr & (0x8000-1)];
    if(arm9->DTCMEnabled && !arm9->DTCMWriteOnly &&
       addr >= arm9->DTCMBase && addr < arm9->DTCMBase + arm9->DTCMSize)
        return *(u16*)&((u8*)arm9->DTCM)[(addr - arm9->DTCMBase) & (0x4000-1)];

    switch(addr >> 24) {
        case 0x02: return *(u16*)&mainRAM[addr & (MAIN_RAM_SIZE-1)];
        case 0x03:
            switch(WRAMCNT & 3) {
                case 0: return *(u16*)&sharedWRAM[addr & (SHARED_WRAM_SIZE-1)];
                case 1: return *(u16*)&sharedWRAM[(addr & (SHARED_WRAM_SIZE/2-1))+SHARED_WRAM_SIZE/2];
                case 2: return *(u16*)&sharedWRAM[addr & (SHARED_WRAM_SIZE/2-1)];
                case 3: return *(u16*)&arm7WRAM[addr & (ARM7_WRAM_SIZE-1)];
            }
            break;
        case 0x04: return nds->IORead16_9(addr);
        case 0x05: return *(u16*)&palette[addr & (PALETTE_SIZE-1)];
        case 0x06: return ReadVRAM16(addr);
        case 0x07: return *(u16*)&OAM[addr & (OAM_SIZE-1)];
        case 0x08: case 0x09:
            if(!rom.empty()) return *(u16*)&rom[addr & romMask];
            return 0xFFFF;
        case 0xFF:
            if(addr >= 0xFFFF0000) return *(u16*)&BIOS9[(addr-0xFFFF0000)&(BIOS9_SIZE-1)];
            break;
    }
    return 0;
}

u32 Memory::ARM9_Read32(u32 addr) {
    addr &= ~3;
    ARM* arm9 = nds->arm9;
    if(arm9->ITCMEnabled && !arm9->ITCMWriteOnly && addr < arm9->ITCMSize)
        return arm9->ITCM[(addr & (0x8000-1)) >> 2];
    if(arm9->DTCMEnabled && !arm9->DTCMWriteOnly &&
       addr >= arm9->DTCMBase && addr < arm9->DTCMBase + arm9->DTCMSize)
        return arm9->DTCM[((addr - arm9->DTCMBase) & (0x4000-1)) >> 2];

    switch(addr >> 24) {
        case 0x02: return *(u32*)&mainRAM[addr & (MAIN_RAM_SIZE-1)];
        case 0x03:
            switch(WRAMCNT & 3) {
                case 0: return *(u32*)&sharedWRAM[addr & (SHARED_WRAM_SIZE-1)];
                case 1: return *(u32*)&sharedWRAM[(addr&(SHARED_WRAM_SIZE/2-1))+SHARED_WRAM_SIZE/2];
                case 2: return *(u32*)&sharedWRAM[addr & (SHARED_WRAM_SIZE/2-1)];
                case 3: return *(u32*)&arm7WRAM[addr & (ARM7_WRAM_SIZE-1)];
            }
            break;
        case 0x04: return nds->IORead32_9(addr);
        case 0x05: return *(u32*)&palette[addr & (PALETTE_SIZE-1)];
        case 0x06: return ReadVRAM32(addr);
        case 0x07: return *(u32*)&OAM[addr & (OAM_SIZE-1)];
        case 0x08: case 0x09:
            if(!rom.empty()) return *(u32*)&rom[addr & romMask];
            return 0xFFFFFFFF;
        case 0xFF:
            if(addr >= 0xFFFF0000) return *(u32*)&BIOS9[(addr-0xFFFF0000)&(BIOS9_SIZE-1)];
            break;
    }
    return 0;
}

void Memory::ARM9_Write8(u32 addr, u8 val) {
    ARM* arm9 = nds->arm9;
    if(arm9->ITCMEnabled && addr < arm9->ITCMSize)
        { ((u8*)arm9->ITCM)[addr & (0x8000-1)] = val; return; }
    if(arm9->DTCMEnabled && addr >= arm9->DTCMBase && addr < arm9->DTCMBase + arm9->DTCMSize)
        { ((u8*)arm9->DTCM)[(addr - arm9->DTCMBase) & (0x4000-1)] = val; return; }

    switch(addr >> 24) {
        case 0x02: mainRAM[addr & (MAIN_RAM_SIZE-1)] = val; break;
        case 0x03:
            switch(WRAMCNT & 3) {
                case 0: sharedWRAM[addr & (SHARED_WRAM_SIZE-1)] = val; break;
                case 1: sharedWRAM[(addr&(SHARED_WRAM_SIZE/2-1))+SHARED_WRAM_SIZE/2] = val; break;
                case 2: sharedWRAM[addr & (SHARED_WRAM_SIZE/2-1)] = val; break;
                case 3: arm7WRAM[addr & (ARM7_WRAM_SIZE-1)] = val; break;
            }
            break;
        case 0x04: nds->IOWrite8_9(addr, val); break;
        case 0x05: palette[addr & (PALETTE_SIZE-1)] = val; break;
        case 0x06: { u8* p = GetVRAMPtr(addr); if(p) *p = val; } break;
        case 0x07: OAM[addr & (OAM_SIZE-1)] = val; break;
    }
}

void Memory::ARM9_Write16(u32 addr, u16 val) {
    addr &= ~1;
    ARM* arm9 = nds->arm9;
    if(arm9->ITCMEnabled && addr < arm9->ITCMSize)
        { *(u16*)&((u8*)arm9->ITCM)[addr & (0x8000-1)] = val; return; }
    if(arm9->DTCMEnabled && addr >= arm9->DTCMBase && addr < arm9->DTCMBase + arm9->DTCMSize)
        { *(u16*)&((u8*)arm9->DTCM)[(addr-arm9->DTCMBase)&(0x4000-1)] = val; return; }

    switch(addr >> 24) {
        case 0x02: *(u16*)&mainRAM[addr & (MAIN_RAM_SIZE-1)] = val; break;
        case 0x03:
            switch(WRAMCNT & 3) {
                case 0: *(u16*)&sharedWRAM[addr & (SHARED_WRAM_SIZE-1)] = val; break;
                case 1: *(u16*)&sharedWRAM[(addr&(SHARED_WRAM_SIZE/2-1))+SHARED_WRAM_SIZE/2] = val; break;
                case 2: *(u16*)&sharedWRAM[addr & (SHARED_WRAM_SIZE/2-1)] = val; break;
                case 3: *(u16*)&arm7WRAM[addr & (ARM7_WRAM_SIZE-1)] = val; break;
            }
            break;
        case 0x04: nds->IOWrite16_9(addr, val); break;
        case 0x05: *(u16*)&palette[addr & (PALETTE_SIZE-1)] = val; break;
        case 0x06: WriteVRAM16(addr, val); break;
        case 0x07: *(u16*)&OAM[addr & (OAM_SIZE-1)] = val; break;
    }
}

void Memory::ARM9_Write32(u32 addr, u32 val) {
    addr &= ~3;
    ARM* arm9 = nds->arm9;
    if(arm9->ITCMEnabled && addr < arm9->ITCMSize)
        { arm9->ITCM[(addr & (0x8000-1)) >> 2] = val; return; }
    if(arm9->DTCMEnabled && addr >= arm9->DTCMBase && addr < arm9->DTCMBase + arm9->DTCMSize)
        { arm9->DTCM[((addr-arm9->DTCMBase)&(0x4000-1)) >> 2] = val; return; }

    switch(addr >> 24) {
        case 0x02: *(u32*)&mainRAM[addr & (MAIN_RAM_SIZE-1)] = val; break;
        case 0x03:
            switch(WRAMCNT & 3) {
                case 0: *(u32*)&sharedWRAM[addr & (SHARED_WRAM_SIZE-1)] = val; break;
                case 1: *(u32*)&sharedWRAM[(addr&(SHARED_WRAM_SIZE/2-1))+SHARED_WRAM_SIZE/2] = val; break;
                case 2: *(u32*)&sharedWRAM[addr & (SHARED_WRAM_SIZE/2-1)] = val; break;
                case 3: *(u32*)&arm7WRAM[addr & (ARM7_WRAM_SIZE-1)] = val; break;
            }
            break;
        case 0x04: nds->IOWrite32_9(addr, val); break;
        case 0x05: *(u32*)&palette[addr & (PALETTE_SIZE-1)] = val; break;
        case 0x06: WriteVRAM32(addr, val); break;
        case 0x07: *(u32*)&OAM[addr & (OAM_SIZE-1)] = val; break;
    }
}

// ARM7 memory (simplified - maps to same regions)
u8  Memory::ARM7_Read8(u32 addr) {
    switch(addr >> 24) {
        case 0x00: return BIOS7[addr & (BIOS7_SIZE-1)];
        case 0x02: return mainRAM[addr & (MAIN_RAM_SIZE-1)];
        case 0x03:
            if(addr & 0x00800000) return arm7WRAM[addr & (ARM7_WRAM_SIZE-1)];
            switch(WRAMCNT & 3) {
                case 0: return arm7WRAM[addr & (ARM7_WRAM_SIZE-1)];
                case 1: return sharedWRAM[addr & (SHARED_WRAM_SIZE/2-1)];
                case 2: return sharedWRAM[(addr&(SHARED_WRAM_SIZE/2-1))+SHARED_WRAM_SIZE/2];
                case 3: return sharedWRAM[addr & (SHARED_WRAM_SIZE-1)];
            }
            break;
        case 0x04: return nds->IORead8_7(addr);
        case 0x06: { u8* p = GetVRAMPtr(addr); return p ? *p : 0; }
        case 0x08: case 0x09:
            if(!rom.empty()) return rom[addr & romMask];
            return 0xFF;
    }
    return 0;
}

u16 Memory::ARM7_Read16(u32 addr) {
    addr &= ~1;
    switch(addr >> 24) {
        case 0x00: return *(u16*)&BIOS7[addr & (BIOS7_SIZE-1)];
        case 0x02: return *(u16*)&mainRAM[addr & (MAIN_RAM_SIZE-1)];
        case 0x03:
            if(addr & 0x00800000) return *(u16*)&arm7WRAM[addr & (ARM7_WRAM_SIZE-1)];
            switch(WRAMCNT & 3) {
                case 0: return *(u16*)&arm7WRAM[addr & (ARM7_WRAM_SIZE-1)];
                case 1: return *(u16*)&sharedWRAM[addr & (SHARED_WRAM_SIZE/2-1)];
                case 2: return *(u16*)&sharedWRAM[(addr&(SHARED_WRAM_SIZE/2-1))+SHARED_WRAM_SIZE/2];
                case 3: return *(u16*)&sharedWRAM[addr & (SHARED_WRAM_SIZE-1)];
            }
            break;
        case 0x04: return nds->IORead16_7(addr);
        case 0x06: return ReadVRAM16(addr);
        case 0x08: case 0x09:
            if(!rom.empty()) return *(u16*)&rom[addr & romMask];
            return 0xFFFF;
    }
    return 0;
}

u32 Memory::ARM7_Read32(u32 addr) {
    addr &= ~3;
    switch(addr >> 24) {
        case 0x00: return *(u32*)&BIOS7[addr & (BIOS7_SIZE-1)];
        case 0x02: return *(u32*)&mainRAM[addr & (MAIN_RAM_SIZE-1)];
        case 0x03:
            if(addr & 0x00800000) return *(u32*)&arm7WRAM[addr & (ARM7_WRAM_SIZE-1)];
            switch(WRAMCNT & 3) {
                case 0: return *(u32*)&arm7WRAM[addr & (ARM7_WRAM_SIZE-1)];
                case 1: return *(u32*)&sharedWRAM[addr & (SHARED_WRAM_SIZE/2-1)];
                case 2: return *(u32*)&sharedWRAM[(addr&(SHARED_WRAM_SIZE/2-1))+SHARED_WRAM_SIZE/2];
                case 3: return *(u32*)&sharedWRAM[addr & (SHARED_WRAM_SIZE-1)];
            }
            break;
        case 0x04: return nds->IORead32_7(addr);
        case 0x06: return ReadVRAM32(addr);
        case 0x08: case 0x09:
            if(!rom.empty()) return *(u32*)&rom[addr & romMask];
            return 0xFFFFFFFF;
    }
    return 0;
}

void Memory::ARM7_Write8(u32 addr, u8 val) {
    switch(addr >> 24) {
        case 0x02: mainRAM[addr & (MAIN_RAM_SIZE-1)] = val; break;
        case 0x03:
            if(addr & 0x00800000) { arm7WRAM[addr & (ARM7_WRAM_SIZE-1)] = val; break; }
            switch(WRAMCNT & 3) {
                case 1: sharedWRAM[addr & (SHARED_WRAM_SIZE/2-1)] = val; break;
                case 2: sharedWRAM[(addr&(SHARED_WRAM_SIZE/2-1))+SHARED_WRAM_SIZE/2] = val; break;
                case 3: sharedWRAM[addr & (SHARED_WRAM_SIZE-1)] = val; break;
                default: arm7WRAM[addr & (ARM7_WRAM_SIZE-1)] = val; break;
            }
            break;
        case 0x04: nds->IOWrite8_7(addr, val); break;
    }
}

void Memory::ARM7_Write16(u32 addr, u16 val) {
    addr &= ~1;
    switch(addr >> 24) {
        case 0x02: *(u16*)&mainRAM[addr & (MAIN_RAM_SIZE-1)] = val; break;
        case 0x03:
            if(addr & 0x00800000) { *(u16*)&arm7WRAM[addr & (ARM7_WRAM_SIZE-1)] = val; break; }
            switch(WRAMCNT & 3) {
                case 1: *(u16*)&sharedWRAM[addr & (SHARED_WRAM_SIZE/2-1)] = val; break;
                case 2: *(u16*)&sharedWRAM[(addr&(SHARED_WRAM_SIZE/2-1))+SHARED_WRAM_SIZE/2] = val; break;
                case 3: *(u16*)&sharedWRAM[addr & (SHARED_WRAM_SIZE-1)] = val; break;
                default: *(u16*)&arm7WRAM[addr & (ARM7_WRAM_SIZE-1)] = val; break;
            }
            break;
        case 0x04: nds->IOWrite16_7(addr, val); break;
        case 0x06: WriteVRAM16(addr, val); break;
    }
}

void Memory::ARM7_Write32(u32 addr, u32 val) {
    addr &= ~3;
    switch(addr >> 24) {
        case 0x02: *(u32*)&mainRAM[addr & (MAIN_RAM_SIZE-1)] = val; break;
        case 0x03:
            if(addr & 0x00800000) { *(u32*)&arm7WRAM[addr & (ARM7_WRAM_SIZE-1)] = val; break; }
            switch(WRAMCNT & 3) {
                case 1: *(u32*)&sharedWRAM[addr & (SHARED_WRAM_SIZE/2-1)] = val; break;
                case 2: *(u32*)&sharedWRAM[(addr&(SHARED_WRAM_SIZE/2-1))+SHARED_WRAM_SIZE/2] = val; break;
                case 3: *(u32*)&sharedWRAM[addr & (SHARED_WRAM_SIZE-1)] = val; break;
                default: *(u32*)&arm7WRAM[addr & (ARM7_WRAM_SIZE-1)] = val; break;
            }
            break;
        case 0x04: nds->IOWrite32_7(addr, val); break;
        case 0x06: WriteVRAM32(addr, val); break;
    }
}

// VRAM mapping
void Memory::UpdateVRAMMapping() {
    memset(VRAM_BGA, 0, sizeof(VRAM_BGA));
    memset(VRAM_OBJ_A, 0, sizeof(VRAM_OBJ_A));
    memset(VRAM_BGB, 0, sizeof(VRAM_BGB));
    memset(VRAM_OBJ_B, 0, sizeof(VRAM_OBJ_B));
    memset(VRAM_LCDC, 0, sizeof(VRAM_LCDC));

    // Bank A: BG-A (0x06000000), OBJ-A (0x06400000), LCDC (0x06800000)
    u8 cntA = VRAMCNT_A;
    if(cntA & 0x80) {
        u8 mst = cntA & 3;
        u8 ofs = (cntA >> 3) & 3;
        if(mst == 0) VRAM_LCDC[0] = VRAM_A;
        else if(mst == 1) VRAM_BGA[ofs & 3] = VRAM_A;
        else if(mst == 2) VRAM_OBJ_A[ofs & 1] = VRAM_A;
    }

    // Bank B: similar to A
    u8 cntB = VRAMCNT_B;
    if(cntB & 0x80) {
        u8 mst = cntB & 3;
        u8 ofs = (cntB >> 3) & 3;
        if(mst == 0) VRAM_LCDC[1] = VRAM_B;
        else if(mst == 1) VRAM_BGA[ofs & 3] = VRAM_B;
        else if(mst == 2) VRAM_OBJ_A[ofs & 1] = VRAM_B;
    }

    // Bank C: BG-B or ARM7 or LCDC
    u8 cntC = VRAMCNT_C;
    if(cntC & 0x80) {
        u8 mst = cntC & 7;
        u8 ofs = (cntC >> 3) & 3;
        if(mst == 0) VRAM_LCDC[2] = VRAM_C;
        else if(mst == 1) VRAM_BGA[ofs & 3] = VRAM_C;
        else if(mst == 4) VRAM_BGB[0] = VRAM_C;
    }

    // Bank D: BG-A or ARM7 or BG-B or LCDC
    u8 cntD = VRAMCNT_D;
    if(cntD & 0x80) {
        u8 mst = cntD & 7;
        u8 ofs = (cntD >> 3) & 3;
        if(mst == 0) VRAM_LCDC[3] = VRAM_D;
        else if(mst == 1) VRAM_BGA[ofs & 3] = VRAM_D;
        else if(mst == 4) VRAM_BGB[0] = VRAM_D;
    }

    // Bank E: BG-A (64KB) or OBJ-A (64KB) or LCDC
    u8 cntE = VRAMCNT_E;
    if(cntE & 0x80) {
        u8 mst = cntE & 7;
        if(mst == 0) VRAM_LCDC[4] = VRAM_E;
        else if(mst == 1) { VRAM_BGA[0]=VRAM_E; VRAM_BGA[1]=VRAM_E+0x4000; VRAM_BGA[2]=VRAM_E+0x8000; VRAM_BGA[3]=VRAM_E+0xC000; }
        else if(mst == 2) { VRAM_OBJ_A[0]=VRAM_E; }
    }

    // Bank F/G: BG-A/OBJ-A sub-banks
    u8 cntF = VRAMCNT_F;
    if(cntF & 0x80) {
        u8 mst = cntF & 7;
        u8 ofs = (cntF >> 3) & 3;
        if(mst == 0) VRAM_LCDC[5] = VRAM_F;
        else if(mst == 1) VRAM_BGA[ofs & 1] = VRAM_F;
        else if(mst == 2) VRAM_OBJ_A[ofs & 1] = VRAM_F;
    }

    u8 cntG = VRAMCNT_G;
    if(cntG & 0x80) {
        u8 mst = cntG & 7;
        u8 ofs = (cntG >> 3) & 3;
        if(mst == 0) VRAM_LCDC[6] = VRAM_G;
        else if(mst == 1) VRAM_BGA[ofs & 1] = VRAM_G;
        else if(mst == 2) VRAM_OBJ_A[ofs & 1] = VRAM_G;
    }

    // Bank H: BG-B (32KB) or LCDC
    // Bank I: BG-B (16KB) or OBJ-B or LCDC
    VRAM_BGB[0] = VRAM_BGB[0] ? VRAM_BGB[0] : VRAM_H;
    VRAM_OBJ_B[0] = VRAM_I;

    // Fallback: always provide valid VRAM
    if(!VRAM_BGA[0]) VRAM_BGA[0] = VRAM_A;
    if(!VRAM_OBJ_A[0]) VRAM_OBJ_A[0] = VRAM_B;
    if(!VRAM_BGB[0]) VRAM_BGB[0] = VRAM_C;
    if(!VRAM_OBJ_B[0]) VRAM_OBJ_B[0] = VRAM_D;
}

u8* Memory::GetVRAMPtr(u32 addr) {
    addr &= 0x00FFFFFF;
    if(addr < 0x80000) {
        // Engine A BG
        u8* bank = VRAM_BGA[(addr >> 17) & 3];
        if(bank) return bank + (addr & 0x1FFFF);
    } else if(addr < 0x100000) {
        // Engine B BG
        u8* bank = VRAM_BGB[(addr >> 17) & 3];
        if(bank) return bank + (addr & 0x1FFFF);
    } else if(addr >= 0x200000 && addr < 0x280000) {
        // Engine B OBJ
        u8* bank = VRAM_OBJ_B[0];
        if(bank) return bank + (addr & 0x1FFFF);
    } else if(addr >= 0x400000 && addr < 0x480000) {
        // Engine A OBJ
        u8* bank = VRAM_OBJ_A[(addr >> 17) & 1];
        if(bank) return bank + (addr & 0x1FFFF);
    } else if(addr >= 0x800000) {
        // LCDC
        int idx = (addr - 0x800000) >> 17;
        if(idx < 9 && VRAM_LCDC[idx]) return VRAM_LCDC[idx] + (addr & 0x1FFFF);
    }
    return nullptr;
}

u16 Memory::ReadVRAM16(u32 addr) {
    u8* p = GetVRAMPtr(addr & ~1);
    return p ? *(u16*)p : 0;
}

u32 Memory::ReadVRAM32(u32 addr) {
    u8* p = GetVRAMPtr(addr & ~3);
    return p ? *(u32*)p : 0;
}

void Memory::WriteVRAM16(u32 addr, u16 val) {
    u8* p = GetVRAMPtr(addr & ~1);
    if(p) *(u16*)p = val;
}

void Memory::WriteVRAM32(u32 addr, u32 val) {
    u8* p = GetVRAMPtr(addr & ~3);
    if(p) *(u32*)p = val;
}

void Memory::SaveSRAM(const std::string& path) {
    if(sram.empty()) return;
    std::ofstream f(path, std::ios::binary);
    if(f) f.write((char*)sram.data(), sram.size());
}

bool Memory::LoadSRAM(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if(!f) return false;
    f.seekg(0, std::ios::end);
    size_t sz = f.tellg();
    f.seekg(0);
    sram.resize(sz);
    f.read((char*)sram.data(), sz);
    return true;
}
