#pragma once
#include "Types.h"
#include <vector>
#include <string>

class NDS;

// Memory regions
#define MAIN_RAM_SIZE    0x400000   // 4MB
#define SHARED_WRAM_SIZE 0x8000     // 32KB
#define ARM7_WRAM_SIZE   0x10000    // 64KB
#define VRAM_A_SIZE      0x20000    // 128KB
#define VRAM_B_SIZE      0x20000
#define VRAM_C_SIZE      0x20000
#define VRAM_D_SIZE      0x20000
#define VRAM_E_SIZE      0x10000
#define VRAM_F_SIZE      0x4000
#define VRAM_G_SIZE      0x4000
#define VRAM_H_SIZE      0x8000
#define VRAM_I_SIZE      0x4000
#define OAM_SIZE         0x800
#define PALETTE_SIZE     0x800
#define BIOS9_SIZE       0x8000
#define BIOS7_SIZE       0x4000
#define ROM_HEADER_SIZE  0x4000

// VRAM bank mapping
struct VRAMBank {
    u8*  data;
    u32  size;
    u8   control;
    bool enabled;
    u32  offset;
};

class Memory {
public:
    NDS* nds;

    // Main memories
    u8 mainRAM[MAIN_RAM_SIZE];
    u8 sharedWRAM[SHARED_WRAM_SIZE];
    u8 arm7WRAM[ARM7_WRAM_SIZE];

    // VRAM banks
    u8 VRAM_A[VRAM_A_SIZE];
    u8 VRAM_B[VRAM_B_SIZE];
    u8 VRAM_C[VRAM_C_SIZE];
    u8 VRAM_D[VRAM_D_SIZE];
    u8 VRAM_E[VRAM_E_SIZE];
    u8 VRAM_F[VRAM_F_SIZE];
    u8 VRAM_G[VRAM_G_SIZE];
    u8 VRAM_H[VRAM_H_SIZE];
    u8 VRAM_I[VRAM_I_SIZE];

    // OAM and palettes
    u8 OAM[OAM_SIZE];
    u8 palette[PALETTE_SIZE];

    // BIOS (HLE - no real BIOS needed)
    u8 BIOS9[BIOS9_SIZE];
    u8 BIOS7[BIOS7_SIZE];

    // ROM data
    std::vector<u8> rom;
    std::vector<u8> sram;  // Save data
    u32 romMask;

    // VRAM control
    u8 VRAMCNT_A, VRAMCNT_B, VRAMCNT_C, VRAMCNT_D;
    u8 VRAMCNT_E, VRAMCNT_F, VRAMCNT_G;
    u8 VRAMSTAT;
    u8 WRAMCNT;

    // VRAM mapping cache (for engines)
    u8* VRAM_BGA[4];    // BG-A VRAM slots (each 128KB)
    u8* VRAM_OBJ_A[2]; // OBJ-A VRAM slots
    u8* VRAM_BGB[4];   // BG-B VRAM slots
    u8* VRAM_OBJ_B[2]; // OBJ-B VRAM slots
    u8* VRAM_LCDC[9];  // LCDC-mode banks

    Memory(NDS* nds);
    void Reset();
    bool LoadROM(const std::string& path);
    bool LoadROM(const u8* data, size_t size);

    // ARM9 memory access
    u8  ARM9_Read8(u32 addr);
    u16 ARM9_Read16(u32 addr);
    u32 ARM9_Read32(u32 addr);
    void ARM9_Write8(u32 addr, u8 val);
    void ARM9_Write16(u32 addr, u16 val);
    void ARM9_Write32(u32 addr, u32 val);

    // ARM7 memory access
    u8  ARM7_Read8(u32 addr);
    u16 ARM7_Read16(u32 addr);
    u32 ARM7_Read32(u32 addr);
    void ARM7_Write8(u32 addr, u8 val);
    void ARM7_Write16(u32 addr, u16 val);
    void ARM7_Write32(u32 addr, u32 val);

    // I/O register access
    u8  IORead8(u32 addr, bool arm9);
    u16 IORead16(u32 addr, bool arm9);
    u32 IORead32(u32 addr, bool arm9);
    void IOWrite8(u32 addr, u8 val, bool arm9);
    void IOWrite16(u32 addr, u16 val, bool arm9);
    void IOWrite32(u32 addr, u32 val, bool arm9);

    // VRAM
    void UpdateVRAMMapping();
    u8*  GetVRAMPtr(u32 addr);
    u16 ReadVRAM16(u32 addr);
    u32 ReadVRAM32(u32 addr);
    void WriteVRAM16(u32 addr, u16 val);
    void WriteVRAM32(u32 addr, u32 val);

    // Save
    void SaveSRAM(const std::string& path);
    bool LoadSRAM(const std::string& path);

    // ROM header helpers
    u32 GetROMEntry9() { if(rom.size()>0x24) return *(u32*)&rom[0x20]; return 0; }
    u32 GetROMOffset9() { if(rom.size()>0x28) return *(u32*)&rom[0x28]; return 0; }
    u32 GetROMSize9() { if(rom.size()>0x2C) return *(u32*)&rom[0x2C]; return 0; }
    u32 GetROMEntry7() { if(rom.size()>0x34) return *(u32*)&rom[0x30]; return 0; }
    u32 GetROMOffset7() { if(rom.size()>0x38) return *(u32*)&rom[0x38]; return 0; }
    u32 GetROMSize7() { if(rom.size()>0x3C) return *(u32*)&rom[0x3C]; return 0; }
};
