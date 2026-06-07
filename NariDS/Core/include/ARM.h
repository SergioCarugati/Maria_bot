#pragma once
#include "Types.h"
#include <functional>

class NDS;

// CPU mode
enum CPUMode {
    MODE_USER       = 0x10,
    MODE_FIQ        = 0x11,
    MODE_IRQ        = 0x12,
    MODE_SVC        = 0x13,
    MODE_ABT        = 0x17,
    MODE_UND        = 0x1B,
    MODE_SYS        = 0x1F,
};

// CPSR flags
#define FLAG_N (1 << 31)
#define FLAG_Z (1 << 30)
#define FLAG_C (1 << 29)
#define FLAG_V (1 << 28)
#define FLAG_Q (1 << 27)
#define FLAG_I (1 << 7)
#define FLAG_F (1 << 6)
#define FLAG_T (1 << 5)

class ARM {
public:
    NDS* nds;
    bool isARM9;
    int cpuID;

    // Registers
    u32 R[16];       // r0-r15 (r13=SP, r14=LR, r15=PC)
    u32 CPSR;
    u32 SPSR;

    // Banked registers
    u32 R_fiq[7];    // r8-r14 FIQ
    u32 R_svc[2];    // r13-r14 SVC
    u32 R_abt[2];    // r13-r14 ABT
    u32 R_irq[2];    // r13-r14 IRQ
    u32 R_und[2];    // r13-r14 UND

    u32 SPSR_fiq, SPSR_svc, SPSR_abt, SPSR_irq, SPSR_und;

    // Pipeline
    u32 pipeline[2];
    bool halted;
    bool irqPending;

    // CP15 (ARM9 only)
    u32 CP15[256];
    u32 ITCM[0x8000 / 4];
    u32 DTCM[0x4000 / 4];
    u32 ITCMBase, ITCMSize;
    u32 DTCMBase, DTCMSize;
    bool ITCMEnabled, DTCMEnabled;
    bool ITCMWriteOnly, DTCMWriteOnly;

    // Cycle counter
    u64 cycles;

    ARM(NDS* nds, bool isARM9);
    void Reset();
    void Step();
    void ExecuteARM(u32 instr);
    void ExecuteTHUMB(u16 instr);

    // Memory access
    u8  Read8(u32 addr);
    u16 Read16(u32 addr);
    u32 Read32(u32 addr);
    void Write8(u32 addr, u8 val);
    void Write16(u32 addr, u16 val);
    void Write32(u32 addr, u32 val);

    // Interrupts
    void TriggerIRQ();
    void TriggerFIQ();

    // Mode switching
    void SwitchMode(u32 newMode);
    void SaveBankedRegs();
    void RestoreBankedRegs();

    // Condition check
    bool CheckCondition(u32 cond);

    // ALU helpers
    u32 ROR(u32 val, u32 amount);
    u32 LSL(u32 val, u32 amount, bool& carry);
    u32 LSR(u32 val, u32 amount, bool& carry);
    u32 ASR(u32 val, u32 amount, bool& carry);
    u32 RRX(u32 val, bool& carry);

    // ARM instruction handlers
    void ARM_DataProc(u32 instr);
    void ARM_Multiply(u32 instr);
    void ARM_MultiplyLong(u32 instr);
    void ARM_SingleSwap(u32 instr);
    void ARM_BranchExchange(u32 instr);
    void ARM_HalfwordTransfer(u32 instr);
    void ARM_SingleTransfer(u32 instr);
    void ARM_BlockTransfer(u32 instr);
    void ARM_Branch(u32 instr);
    void ARM_CoprocessorTransfer(u32 instr);
    void ARM_SWI(u32 instr);

    // THUMB instruction handlers
    void THUMB_MoveShifted(u16 instr);
    void THUMB_AddSub(u16 instr);
    void THUMB_ImmOp(u16 instr);
    void THUMB_ALU(u16 instr);
    void THUMB_HiRegOp(u16 instr);
    void THUMB_PCRelLoad(u16 instr);
    void THUMB_RegOffTransfer(u16 instr);
    void THUMB_SignExtTransfer(u16 instr);
    void THUMB_ImmOffTransfer(u16 instr);
    void THUMB_HalfwordTransfer(u16 instr);
    void THUMB_SPRelTransfer(u16 instr);
    void THUMB_LoadAddress(u16 instr);
    void THUMB_AddSP(u16 instr);
    void THUMB_PushPop(u16 instr);
    void THUMB_MultipleTransfer(u16 instr);
    void THUMB_CondBranch(u16 instr);
    void THUMB_SWI(u16 instr);
    void THUMB_Branch(u16 instr);
    void THUMB_LongBranch(u16 instr);

    // HLE BIOS
    void HLE_SWI(u32 num);

    inline bool IsThumb() { return (CPSR & FLAG_T) != 0; }
    inline bool IsARM9() { return isARM9; }
    inline u32 PC() { return R[15]; }
    inline u32& SP() { return R[13]; }
    inline u32& LR() { return R[14]; }

    // Inline flag setters
    inline void SetN(bool v) { if(v) CPSR |= FLAG_N; else CPSR &= ~FLAG_N; }
    inline void SetZ(bool v) { if(v) CPSR |= FLAG_Z; else CPSR &= ~FLAG_Z; }
    inline void SetC(bool v) { if(v) CPSR |= FLAG_C; else CPSR &= ~FLAG_C; }
    inline void SetV(bool v) { if(v) CPSR |= FLAG_V; else CPSR &= ~FLAG_V; }
    inline bool GetN() { return (CPSR & FLAG_N) != 0; }
    inline bool GetZ() { return (CPSR & FLAG_Z) != 0; }
    inline bool GetC() { return (CPSR & FLAG_C) != 0; }
    inline bool GetV() { return (CPSR & FLAG_V) != 0; }

    // Overflow detection
    inline bool AddOverflow(u32 a, u32 b, u32 r) {
        return ((a ^ r) & (b ^ r)) >> 31;
    }
    inline bool SubOverflow(u32 a, u32 b, u32 r) {
        return ((a ^ b) & (a ^ r)) >> 31;
    }
};
