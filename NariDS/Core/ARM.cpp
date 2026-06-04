#include "include/ARM.h"
#include "include/NDS.h"
#include "include/Memory.h"
#include <cstring>
#include <cstdio>

ARM::ARM(NDS* nds, bool isARM9) : nds(nds), isARM9(isARM9) {
    cpuID = isARM9 ? 9 : 7;
    memset(CP15, 0, sizeof(CP15));
    memset(ITCM, 0, sizeof(ITCM));
    memset(DTCM, 0, sizeof(DTCM));
    Reset();
}

void ARM::Reset() {
    memset(R, 0, sizeof(R));
    memset(R_fiq, 0, sizeof(R_fiq));
    memset(R_svc, 0, sizeof(R_svc));
    memset(R_abt, 0, sizeof(R_abt));
    memset(R_irq, 0, sizeof(R_irq));
    memset(R_und, 0, sizeof(R_und));
    CPSR = MODE_SVC | FLAG_I | FLAG_F;
    SPSR = SPSR_fiq = SPSR_svc = SPSR_abt = SPSR_irq = SPSR_und = 0;
    halted = false;
    irqPending = false;
    cycles = 0;

    // CP15 defaults (ARM9)
    if(isARM9) {
        ITCMBase = 0; ITCMSize = 0x8000;
        DTCMBase = 0x027C0000; DTCMSize = 0x4000;
        ITCMEnabled = true; DTCMEnabled = true;
        ITCMWriteOnly = false; DTCMWriteOnly = false;
    }
}

void ARM::Step() {
    if(halted) {
        cycles++;
        return;
    }

    // Check IRQ
    if(irqPending && !(CPSR & FLAG_I)) {
        TriggerIRQ();
        irqPending = false;
    }

    u32 pc = R[15];
    if(CPSR & FLAG_T) {
        // THUMB mode
        u16 instr = Read16(pc - 2);
        R[15] += 2;
        ExecuteTHUMB(instr);
    } else {
        // ARM mode
        u32 instr = Read32(pc - 4);
        R[15] += 4;

        // Check condition
        if(CheckCondition(instr >> 28)) {
            ExecuteARM(instr);
        }
    }
    cycles++;
}

bool ARM::CheckCondition(u32 cond) {
    bool n = GetN(), z = GetZ(), c = GetC(), v = GetV();
    switch(cond) {
        case 0x0: return z;                   // EQ
        case 0x1: return !z;                  // NE
        case 0x2: return c;                   // CS/HS
        case 0x3: return !c;                  // CC/LO
        case 0x4: return n;                   // MI
        case 0x5: return !n;                  // PL
        case 0x6: return v;                   // VS
        case 0x7: return !v;                  // VC
        case 0x8: return c && !z;             // HI
        case 0x9: return !c || z;             // LS
        case 0xA: return n == v;              // GE
        case 0xB: return n != v;              // LT
        case 0xC: return !z && (n == v);      // GT
        case 0xD: return z || (n != v);       // LE
        case 0xE: return true;                // AL
        default:  return false;               // NV
    }
}

u32 ARM::ROR(u32 val, u32 amount) {
    if(!amount) return val;
    amount &= 31;
    return (val >> amount) | (val << (32 - amount));
}

u32 ARM::LSL(u32 val, u32 amount, bool& carry) {
    if(amount == 0) return val;
    if(amount >= 32) {
        carry = (amount == 32) ? (val & 1) : false;
        return 0;
    }
    carry = (val >> (32 - amount)) & 1;
    return val << amount;
}

u32 ARM::LSR(u32 val, u32 amount, bool& carry) {
    if(amount == 0) return val;
    if(amount >= 32) {
        carry = (amount == 32) ? ((val >> 31) & 1) : false;
        return 0;
    }
    carry = (val >> (amount - 1)) & 1;
    return val >> amount;
}

u32 ARM::ASR(u32 val, u32 amount, bool& carry) {
    if(amount == 0) return val;
    if(amount >= 32) {
        carry = (val >> 31) & 1;
        return (s32)val >> 31;
    }
    carry = (val >> (amount - 1)) & 1;
    return (s32)val >> amount;
}

u32 ARM::RRX(u32 val, bool& carry) {
    bool oldCarry = carry;
    carry = val & 1;
    return (val >> 1) | ((u32)oldCarry << 31);
}

void ARM::ExecuteARM(u32 instr) {
    u32 bits_27_20 = (instr >> 20) & 0xFF;
    u32 bits_7_4   = (instr >> 4) & 0xF;

    // Decode ARM instruction
    if((instr & 0x0FFFFFF0) == 0x012FFF10) {
        ARM_BranchExchange(instr);
    } else if((instr & 0x0F000000) == 0x0F000000) {
        ARM_SWI(instr);
    } else if((instr & 0x0E000000) == 0x0A000000) {
        ARM_Branch(instr);
    } else if((instr & 0x0C000000) == 0x04000000) {
        ARM_SingleTransfer(instr);
    } else if((instr & 0x0E000000) == 0x08000000) {
        ARM_BlockTransfer(instr);
    } else if((instr & 0x0FC000F0) == 0x00000090) {
        ARM_Multiply(instr);
    } else if((instr & 0x0F8000F0) == 0x00800090) {
        ARM_MultiplyLong(instr);
    } else if((instr & 0x0FB00FF0) == 0x01000090) {
        ARM_SingleSwap(instr);
    } else if((instr & 0x0E400F90) == 0x00000090 || (instr & 0x0E400090) == 0x00400090) {
        ARM_HalfwordTransfer(instr);
    } else if((instr & 0x0E000000) == 0x0C000000) {
        ARM_CoprocessorTransfer(instr);
    } else if((instr & 0x0C000000) == 0x00000000) {
        ARM_DataProc(instr);
    }
}

void ARM::ARM_DataProc(u32 instr) {
    bool I   = (instr >> 25) & 1;
    u32  op  = (instr >> 21) & 0xF;
    bool S   = (instr >> 20) & 1;
    u32  Rn  = (instr >> 16) & 0xF;
    u32  Rd  = (instr >> 12) & 0xF;

    u32 op1 = R[Rn];
    if(Rn == 15) op1 = R[15] + (I ? 0 : ((instr & 0x10) ? 4 : 0));

    u32 op2;
    bool carry = GetC();

    if(I) {
        u32 imm   = instr & 0xFF;
        u32 rot   = ((instr >> 8) & 0xF) * 2;
        op2 = ROR(imm, rot);
        if(rot) carry = (op2 >> 31) & 1;
    } else {
        u32 rm    = instr & 0xF;
        u32 rmVal = R[rm];
        if(rm == 15) rmVal = R[15] + ((instr & 0x10) ? 4 : 0);

        u32 shiftType = (instr >> 5) & 3;
        u32 shiftAmt;

        if(instr & 0x10) {
            // Register shift
            u32 rs = (instr >> 8) & 0xF;
            shiftAmt = R[rs] & 0xFF;
        } else {
            shiftAmt = (instr >> 7) & 0x1F;
        }

        switch(shiftType) {
            case 0: op2 = shiftAmt ? LSL(rmVal, shiftAmt, carry) : rmVal; break;
            case 1: op2 = shiftAmt ? LSR(rmVal, shiftAmt, carry) : (carry = (rmVal >> 31) & 1, 0); break;
            case 2: op2 = shiftAmt ? ASR(rmVal, shiftAmt, carry) : (carry = (rmVal >> 31) & 1, (s32)rmVal >> 31); break;
            case 3: op2 = shiftAmt ? ROR(rmVal, shiftAmt) : RRX(rmVal, carry); break;
            default: op2 = 0;
        }
    }

    u32 result = 0;
    bool writeResult = true;

    switch(op) {
        case 0x0: result = op1 & op2; break;               // AND
        case 0x1: result = op1 ^ op2; break;               // EOR
        case 0x2: result = op1 - op2;                      // SUB
            if(S) { SetC(op1 >= op2); SetV(SubOverflow(op1, op2, result)); }
            break;
        case 0x3: result = op2 - op1;                      // RSB
            if(S) { SetC(op2 >= op1); SetV(SubOverflow(op2, op1, result)); }
            break;
        case 0x4: result = op1 + op2;                      // ADD
            if(S) { SetC(result < op1); SetV(AddOverflow(op1, op2, result)); }
            break;
        case 0x5: { u64 r = (u64)op1 + op2 + GetC(); result = (u32)r; // ADC
            if(S) { SetC(r >> 32); SetV(AddOverflow(op1, op2, result)); } }
            break;
        case 0x6: { u64 r = (u64)op1 - op2 - !GetC(); result = (u32)r; // SBC
            if(S) { SetC(r >> 32); SetV(SubOverflow(op1, op2, result)); } }
            break;
        case 0x7: { u64 r = (u64)op2 - op1 - !GetC(); result = (u32)r; // RSC
            if(S) { SetC(r >> 32); SetV(SubOverflow(op2, op1, result)); } }
            break;
        case 0x8: result = op1 & op2; writeResult = false; break; // TST
        case 0x9: result = op1 ^ op2; writeResult = false; break; // TEQ
        case 0xA: result = op1 - op2;                             // CMP
            if(S) { SetC(op1 >= op2); SetV(SubOverflow(op1, op2, result)); }
            writeResult = false; break;
        case 0xB: result = op1 + op2; writeResult = false; break; // CMN
        case 0xC: result = op1 | op2; break;               // ORR
        case 0xD: result = op2; break;                     // MOV
        case 0xE: result = op1 & ~op2; break;              // BIC
        case 0xF: result = ~op2; break;                    // MVN
    }

    if(S) {
        if(Rd == 15) {
            // Restore CPSR from SPSR
            u32 spsr = SPSR;
            SwitchMode(spsr & 0x1F);
            CPSR = spsr;
        } else {
            SetN(result >> 31);
            SetZ(result == 0);
            if(op != 0x2 && op != 0x3 && op != 0x4 && op != 0x5 &&
               op != 0x6 && op != 0x7 && op != 0xA && op != 0xB)
                SetC(carry);
        }
    }

    if(writeResult) {
        R[Rd] = result;
        if(Rd == 15) {
            if(CPSR & FLAG_T) R[15] = (result & ~1) + 2;
            else R[15] = (result & ~3) + 4;
        }
    }
}

void ARM::ARM_Multiply(u32 instr) {
    bool A = (instr >> 21) & 1;
    bool S = (instr >> 20) & 1;
    u32 Rd = (instr >> 16) & 0xF;
    u32 Rn = (instr >> 12) & 0xF;
    u32 Rs = (instr >> 8) & 0xF;
    u32 Rm = instr & 0xF;

    u32 result = R[Rm] * R[Rs];
    if(A) result += R[Rn];

    R[Rd] = result;
    if(S) { SetN(result >> 31); SetZ(result == 0); }
}

void ARM::ARM_MultiplyLong(u32 instr) {
    bool U  = (instr >> 22) & 1;
    bool A  = (instr >> 21) & 1;
    bool S  = (instr >> 20) & 1;
    u32 RdH = (instr >> 16) & 0xF;
    u32 RdL = (instr >> 12) & 0xF;
    u32 Rs  = (instr >> 8) & 0xF;
    u32 Rm  = instr & 0xF;

    u64 result;
    if(U) result = (s64)(s32)R[Rm] * (s64)(s32)R[Rs];
    else  result = (u64)R[Rm] * (u64)R[Rs];

    if(A) result += ((u64)R[RdH] << 32) | R[RdL];

    R[RdL] = result & 0xFFFFFFFF;
    R[RdH] = result >> 32;
    if(S) { SetN(result >> 63); SetZ(result == 0); }
}

void ARM::ARM_SingleSwap(u32 instr) {
    bool B  = (instr >> 22) & 1;
    u32 Rn  = (instr >> 16) & 0xF;
    u32 Rd  = (instr >> 12) & 0xF;
    u32 Rm  = instr & 0xF;

    u32 addr = R[Rn];
    if(B) {
        u8 tmp = Read8(addr);
        Write8(addr, R[Rm]);
        R[Rd] = tmp;
    } else {
        u32 tmp = Read32(addr);
        Write32(addr, R[Rm]);
        R[Rd] = ROR(tmp, (addr & 3) * 8);
    }
}

void ARM::ARM_BranchExchange(u32 instr) {
    u32 Rn = instr & 0xF;
    u32 addr = R[Rn];

    if(addr & 1) {
        CPSR |= FLAG_T;
        R[15] = (addr & ~1) + 2;
    } else {
        CPSR &= ~FLAG_T;
        R[15] = (addr & ~3) + 4;
    }
}

void ARM::ARM_HalfwordTransfer(u32 instr) {
    bool P = (instr >> 24) & 1;
    bool U = (instr >> 23) & 1;
    bool I = (instr >> 22) & 1;
    bool W = (instr >> 21) & 1;
    bool L = (instr >> 20) & 1;
    u32 Rn = (instr >> 16) & 0xF;
    u32 Rd = (instr >> 12) & 0xF;
    u32 sh = (instr >> 5) & 3;

    u32 offset;
    if(I) offset = ((instr >> 4) & 0xF0) | (instr & 0xF);
    else  offset = R[instr & 0xF];

    u32 addr = R[Rn];
    if(P) {
        if(U) addr += offset; else addr -= offset;
    }

    if(L) {
        u32 val;
        switch(sh) {
            case 1: val = Read16(addr & ~1); if(addr & 1) val = (val >> 8) | (val << 24); break;
            case 2: val = (s32)(s8)Read8(addr); break;
            case 3: val = (s32)(s16)Read16(addr & ~1); break;
            default: val = 0;
        }
        R[Rd] = val;
        if(Rd == 15) R[15] = (val & ~3) + 4;
    } else {
        if(sh == 1) Write16(addr, R[Rd]);
        else if(sh == 2) Write8(addr, R[Rd]);
        else if(sh == 3) { Write8(addr, R[Rd]); Write8(addr+1, R[(Rd+1)&0xF]); }
    }

    if(!P) {
        if(U) addr = R[Rn] + offset; else addr = R[Rn] - offset;
    }
    if(W || !P) if(Rn != Rd) R[Rn] = addr;
}

void ARM::ARM_SingleTransfer(u32 instr) {
    bool I = (instr >> 25) & 1;
    bool P = (instr >> 24) & 1;
    bool U = (instr >> 23) & 1;
    bool B = (instr >> 22) & 1;
    bool W = (instr >> 21) & 1;
    bool L = (instr >> 20) & 1;
    u32 Rn = (instr >> 16) & 0xF;
    u32 Rd = (instr >> 12) & 0xF;

    u32 offset;
    if(!I) {
        offset = instr & 0xFFF;
    } else {
        u32 rm = instr & 0xF;
        u32 shiftType = (instr >> 5) & 3;
        u32 shiftAmt  = (instr >> 7) & 0x1F;
        u32 rmVal = R[rm];
        bool carry = GetC();
        switch(shiftType) {
            case 0: offset = shiftAmt ? LSL(rmVal, shiftAmt, carry) : rmVal; break;
            case 1: offset = shiftAmt ? LSR(rmVal, shiftAmt, carry) : 0; break;
            case 2: offset = shiftAmt ? (u32)((s32)rmVal >> shiftAmt) : (u32)((s32)rmVal >> 31); break;
            case 3: offset = shiftAmt ? ROR(rmVal, shiftAmt) : RRX(rmVal, carry); break;
            default: offset = 0;
        }
    }

    u32 base = R[Rn];
    if(Rn == 15) base = R[15] & ~3;

    u32 addr = base;
    if(P) { if(U) addr += offset; else addr -= offset; }

    if(L) {
        u32 val;
        if(B) val = Read8(addr);
        else { val = Read32(addr & ~3); val = ROR(val, (addr & 3) * 8); }
        R[Rd] = val;
        if(Rd == 15) R[15] = (val & ~3) + 4;
    } else {
        u32 val = R[Rd];
        if(Rd == 15) val = R[15] + 4;
        if(B) Write8(addr, val);
        else  Write32(addr & ~3, val);
    }

    if(!P) { if(U) addr = base + offset; else addr = base - offset; }
    if((W || !P) && Rn != Rd) R[Rn] = addr;
}

void ARM::ARM_BlockTransfer(u32 instr) {
    bool P = (instr >> 24) & 1;
    bool U = (instr >> 23) & 1;
    bool S = (instr >> 22) & 1;
    bool W = (instr >> 21) & 1;
    bool L = (instr >> 20) & 1;
    u32 Rn = (instr >> 16) & 0xF;
    u16 regList = instr & 0xFFFF;

    u32 base = R[Rn];
    int count = __builtin_popcount(regList);
    u32 addr = U ? base : (base - count * 4);
    if(!U && P) addr += 4;
    if(U && P) addr += 4;
    else if(!U && !P) {}
    // Simplified: just enumerate in correct order
    u32 start = U ? base : (base - count * 4);
    if(P && U) start += 4;
    else if(P && !U) start = base - count*4 + 4;
    else if(!P && !U) start = base - count*4;

    // Use banked regs for S bit (user mode transfer)
    u32 savedMode = CPSR & 0x1F;

    u32 curAddr = U ? (P ? base+4 : base) : (P ? base - count*4 : base - count*4 + 4);
    if(!U && !P) curAddr = base - count*4;
    // Recompute cleanly
    u32 lowest = U ? base : (base - count*4);
    if(P && U) lowest = base + 4;
    else if(!P && !U) lowest = base - count*4;
    else if(!P && U) lowest = base;
    else lowest = base - count*4 + 4;

    // Correct calculation
    u32 startAddr;
    if(U) startAddr = P ? base + 4 : base;
    else  startAddr = P ? base - (u32)count*4 : base - (u32)count*4 + 4;

    u32 a = startAddr;
    for(int i = 0; i < 16; i++) {
        if(regList & (1 << i)) {
            if(L) {
                u32 val = Read32(a);
                if(S && i != 15) {
                    // User mode register
                } else {
                    R[i] = val;
                    if(i == 15) {
                        if(S) {
                            u32 spsr = SPSR;
                            SwitchMode(spsr & 0x1F);
                            CPSR = spsr;
                        }
                        R[15] = (val & ~3) + 4;
                    }
                }
            } else {
                u32 val = R[i];
                if(i == 15) val = R[15] + 4;
                Write32(a, val);
            }
            a += 4;
        }
    }

    if(W) {
        if(U) R[Rn] = base + count * 4;
        else  R[Rn] = base - count * 4;
    }
}

void ARM::ARM_Branch(u32 instr) {
    bool L = (instr >> 24) & 1;
    s32 offset = (s32)(instr << 8) >> 6;  // Sign extend and shift

    if(L) R[14] = R[15] - 4;  // LR = next instruction
    R[15] = (R[15] - 4 + offset) & ~3;
    R[15] += 4;  // Account for pipeline
}

void ARM::ARM_CoprocessorTransfer(u32 instr) {
    if(!isARM9) return;

    bool L = (instr >> 20) & 1;
    u32 CRn = (instr >> 16) & 0xF;
    u32 Rd  = (instr >> 12) & 0xF;
    u32 cp  = (instr >> 8) & 0xF;
    u32 op  = (instr >> 5) & 7;
    u32 CRm = instr & 0xF;

    if(cp != 15) return;  // Only CP15

    u32 regIdx = (CRn << 4) | CRm;

    if(L) {
        // MRC - read from CP15
        u32 val = 0;
        switch(CRn) {
            case 0: val = 0x41059461; break;  // ID code
            case 1: val = CP15[1]; break;
            case 2: val = CP15[2]; break;
            case 3: val = CP15[3]; break;
            case 5: val = CP15[5]; break;
            case 6: val = CP15[6]; break;
            case 7: val = 0; break;
            case 9: // TCM info
                if(CRm == 1) val = ITCMBase | (1 << 18);
                else if(CRm == 2) val = DTCMBase | (1 << 12);
                break;
        }
        if(Rd != 15) R[Rd] = val;
        else { SetN(val >> 31); SetZ(!val); SetC((val >> 29) & 1); SetV((val >> 28) & 1); }
    } else {
        // MCR - write to CP15
        u32 val = R[Rd];
        switch(CRn) {
            case 1: CP15[1] = val; break;
            case 2: CP15[2] = val; break;
            case 3: CP15[3] = val; break;
            case 5: CP15[5] = val; break;
            case 6: CP15[6] = val; break;
            case 7: // Cache operations (no-op for interpreter)
                break;
            case 9: // TCM control
                if(CRm == 1) {
                    ITCMEnabled = (val & 1);
                    ITCMWriteOnly = (val & 2);
                    ITCMBase = val & 0xFFFFF000;
                    u32 sz = (val >> 1) & 0x1F;
                    ITCMSize = 512 << sz;
                } else if(CRm == 2) {
                    DTCMEnabled = (val & 1);
                    DTCMWriteOnly = (val & 2);
                    DTCMBase = val & 0xFFFFF000;
                    u32 sz = (val >> 1) & 0x1F;
                    DTCMSize = 512 << sz;
                }
                break;
        }
    }
}

void ARM::ARM_SWI(u32 instr) {
    u32 num = (instr >> 16) & 0xFF;
    if(isARM9) HLE_SWI(num);
    else HLE_SWI(num);
}

// THUMB implementation
void ARM::ExecuteTHUMB(u16 instr) {
    u32 id = instr >> 13;
    switch(id) {
        case 0: // Shift by immediate / Add/Sub
            if(((instr >> 11) & 3) == 3) THUMB_AddSub(instr);
            else THUMB_MoveShifted(instr);
            break;
        case 1: THUMB_ImmOp(instr); break;
        case 2:
            if(!(instr & 0x1000)) {
                if((instr & 0x0C00) == 0x0400) {
                    if(instr & 0x0200) THUMB_HiRegOp(instr);
                    else THUMB_ALU(instr);
                } else THUMB_PCRelLoad(instr);
            } else THUMB_RegOffTransfer(instr);
            break;
        case 3: THUMB_ImmOffTransfer(instr); break;
        case 4:
            if(instr & 0x1000) THUMB_SPRelTransfer(instr);
            else THUMB_HalfwordTransfer(instr);
            break;
        case 5:
            if(instr & 0x1000) {
                if((instr & 0x0F00) == 0x0E00) THUMB_SWI(instr);
                else THUMB_CondBranch(instr);
            } else {
                if(instr & 0x0400) THUMB_PushPop(instr);
                else THUMB_LoadAddress(instr);
            }
            break;
        case 6:
            if(instr & 0x1000) THUMB_Branch(instr);
            else THUMB_MultipleTransfer(instr);
            break;
        case 7: THUMB_LongBranch(instr); break;
    }
}

void ARM::THUMB_MoveShifted(u16 instr) {
    u32 op  = (instr >> 11) & 3;
    u32 amt = (instr >> 6) & 0x1F;
    u32 Rs  = (instr >> 3) & 7;
    u32 Rd  = instr & 7;
    bool carry = GetC();
    u32 result;
    switch(op) {
        case 0: result = amt ? LSL(R[Rs], amt, carry) : R[Rs]; break;
        case 1: result = amt ? LSR(R[Rs], amt, carry) : (carry=(R[Rs]>>31)&1, 0); break;
        case 2: result = amt ? ASR(R[Rs], amt, carry) : (carry=(R[Rs]>>31)&1, (s32)R[Rs]>>31); break;
        default: result = 0;
    }
    R[Rd] = result;
    SetN(result >> 31); SetZ(!result); SetC(carry);
}

void ARM::THUMB_AddSub(u16 instr) {
    bool I  = (instr >> 10) & 1;
    bool op = (instr >> 9) & 1;
    u32 nn  = (instr >> 6) & 7;
    u32 Rs  = (instr >> 3) & 7;
    u32 Rd  = instr & 7;
    u32 op2 = I ? nn : R[nn];
    u32 a = R[Rs], b = op2;
    u32 result = op ? a - b : a + b;
    R[Rd] = result;
    SetN(result >> 31); SetZ(!result);
    if(op) { SetC(a >= b); SetV(SubOverflow(a, b, result)); }
    else   { SetC(result < a); SetV(AddOverflow(a, b, result)); }
}

void ARM::THUMB_ImmOp(u16 instr) {
    u32 op  = (instr >> 11) & 3;
    u32 Rd  = (instr >> 8) & 7;
    u32 imm = instr & 0xFF;
    u32 a = R[Rd], result;
    switch(op) {
        case 0: R[Rd] = result = imm; break;
        case 1: result = a - imm; SetC(a >= imm); SetV(SubOverflow(a,imm,result)); break;
        case 2: R[Rd] = result = a + imm; SetC(result < a); SetV(AddOverflow(a,imm,result)); break;
        case 3: result = a - imm; R[Rd] = result; SetC(a >= imm); SetV(SubOverflow(a,imm,result)); break;
    }
    SetN(result >> 31); SetZ(!result);
}

void ARM::THUMB_ALU(u16 instr) {
    u32 op = (instr >> 6) & 0xF;
    u32 Rs = (instr >> 3) & 7;
    u32 Rd = instr & 7;
    u32 a = R[Rd], b = R[Rs], result = 0;
    bool carry = GetC(), writeResult = true;
    switch(op) {
        case 0x0: result = a & b; break;
        case 0x1: result = a ^ b; break;
        case 0x2: result = b&31 ? LSL(a, b&31, carry) : a; R[Rd]=result; SetN(result>>31);SetZ(!result);SetC(carry);return;
        case 0x3: result = b&31 ? LSR(a, b&31, carry) : (carry=(a>>31)&1,0); R[Rd]=result; SetN(result>>31);SetZ(!result);SetC(carry);return;
        case 0x4: result = b&31 ? ASR(a, b&31, carry) : (carry=(a>>31)&1,(s32)a>>31); R[Rd]=result; SetN(result>>31);SetZ(!result);SetC(carry);return;
        case 0x5: { u64 r=(u64)a+b+GetC(); result=(u32)r; SetC(r>>32); SetV(AddOverflow(a,b,result)); } break;
        case 0x6: { u64 r=(u64)a-b-!GetC(); result=(u32)r; SetC(r>>32); SetV(SubOverflow(a,b,result)); } break;
        case 0x7: result = b&31 ? ROR(a,b&31) : a; R[Rd]=result; SetN(result>>31);SetZ(!result);return;
        case 0x8: result = a & b; writeResult = false; break;
        case 0x9: result = 0 - b; SetC(b==0); SetV(SubOverflow(0,b,result)); break;
        case 0xA: result = a - b; writeResult = false; SetC(a>=b); SetV(SubOverflow(a,b,result)); break;
        case 0xB: result = a + b; writeResult = false; SetC(result<a); SetV(AddOverflow(a,b,result)); break;
        case 0xC: result = a | b; break;
        case 0xD: { u64 r=(u64)a*b; result=(u32)r; R[Rd]=result; SetN(result>>31);SetZ(!result);return; }
        case 0xE: result = a & ~b; break;
        case 0xF: result = ~b; break;
    }
    if(writeResult) R[Rd] = result;
    SetN(result>>31); SetZ(!result);
}

void ARM::THUMB_HiRegOp(u16 instr) {
    u32 op = (instr >> 8) & 3;
    u32 H1 = (instr >> 7) & 1;
    u32 H2 = (instr >> 6) & 1;
    u32 Rs = ((instr >> 3) & 7) | (H2 << 3);
    u32 Rd = (instr & 7) | (H1 << 3);

    switch(op) {
        case 0: // ADD
            R[Rd] += R[Rs];
            if(Rd == 15) R[15] = (R[15] & ~1) + 2;
            break;
        case 1: // CMP
            { u32 result = R[Rd] - R[Rs];
              SetN(result>>31); SetZ(!result); SetC(R[Rd]>=R[Rs]); SetV(SubOverflow(R[Rd],R[Rs],result)); }
            break;
        case 2: // MOV
            R[Rd] = R[Rs];
            if(Rd == 15) R[15] = (R[15] & ~1) + 2;
            break;
        case 3: // BX/BLX
            if(instr & 0x80) R[14] = R[15] - 1;  // BLX
            if(R[Rs] & 1) { CPSR |= FLAG_T; R[15] = (R[Rs] & ~1) + 2; }
            else { CPSR &= ~FLAG_T; R[15] = (R[Rs] & ~3) + 4; }
            break;
    }
}

void ARM::THUMB_PCRelLoad(u16 instr) {
    u32 Rd  = (instr >> 8) & 7;
    u32 imm = (instr & 0xFF) << 2;
    u32 addr = (R[15] & ~3) + imm;
    R[Rd] = Read32(addr);
}

void ARM::THUMB_RegOffTransfer(u16 instr) {
    bool L = (instr >> 11) & 1;
    bool B = (instr >> 10) & 1;
    u32 Ro = (instr >> 6) & 7;
    u32 Rb = (instr >> 3) & 7;
    u32 Rd = instr & 7;
    u32 addr = R[Rb] + R[Ro];
    if(L) R[Rd] = B ? Read8(addr) : Read32(addr & ~3);
    else  { if(B) Write8(addr, R[Rd]); else Write32(addr & ~3, R[Rd]); }
}

void ARM::THUMB_SignExtTransfer(u16 instr) {
    u32 op = (instr >> 10) & 3;
    u32 Ro = (instr >> 6) & 7;
    u32 Rb = (instr >> 3) & 7;
    u32 Rd = instr & 7;
    u32 addr = R[Rb] + R[Ro];
    switch(op) {
        case 0: Write16(addr, R[Rd]); break;
        case 1: R[Rd] = (s32)(s8)Read8(addr); break;
        case 2: R[Rd] = Read16(addr); break;
        case 3: R[Rd] = (s32)(s16)Read16(addr); break;
    }
}

void ARM::THUMB_ImmOffTransfer(u16 instr) {
    bool B = (instr >> 12) & 1;
    bool L = (instr >> 11) & 1;
    u32 off = (instr >> 6) & 0x1F;
    u32 Rb  = (instr >> 3) & 7;
    u32 Rd  = instr & 7;
    u32 addr = R[Rb] + (B ? off : off * 4);
    if(L) R[Rd] = B ? Read8(addr) : Read32(addr & ~3);
    else  { if(B) Write8(addr, R[Rd]); else Write32(addr & ~3, R[Rd]); }
}

void ARM::THUMB_HalfwordTransfer(u16 instr) {
    bool L  = (instr >> 11) & 1;
    u32 off = ((instr >> 6) & 0x1F) * 2;
    u32 Rb  = (instr >> 3) & 7;
    u32 Rd  = instr & 7;
    u32 addr = R[Rb] + off;
    if(L) R[Rd] = Read16(addr);
    else  Write16(addr, R[Rd]);
}

void ARM::THUMB_SPRelTransfer(u16 instr) {
    bool L  = (instr >> 11) & 1;
    u32 Rd  = (instr >> 8) & 7;
    u32 imm = (instr & 0xFF) * 4;
    u32 addr = R[13] + imm;
    if(L) R[Rd] = Read32(addr);
    else  Write32(addr, R[Rd]);
}

void ARM::THUMB_LoadAddress(u16 instr) {
    bool SP = (instr >> 11) & 1;
    u32 Rd  = (instr >> 8) & 7;
    u32 imm = (instr & 0xFF) * 4;
    R[Rd] = SP ? (R[13] + imm) : ((R[15] & ~3) + imm);
}

void ARM::THUMB_AddSP(u16 instr) {
    bool neg = (instr >> 7) & 1;
    u32 imm  = (instr & 0x7F) * 4;
    if(neg) R[13] -= imm; else R[13] += imm;
}

void ARM::THUMB_PushPop(u16 instr) {
    bool L   = (instr >> 11) & 1;
    bool R14 = (instr >> 8) & 1;
    u8   list = instr & 0xFF;

    if(L) {
        u32 addr = R[13];
        for(int i = 0; i < 8; i++) {
            if(list & (1 << i)) { R[i] = Read32(addr); addr += 4; }
        }
        if(R14) {
            u32 val = Read32(addr); addr += 4;
            if(val & 1) { CPSR |= FLAG_T; R[15] = (val & ~1) + 2; }
            else { CPSR &= ~FLAG_T; R[15] = (val & ~3) + 4; }
        }
        R[13] = addr;
    } else {
        int count = __builtin_popcount(list) + (R14 ? 1 : 0);
        u32 addr = R[13] - count * 4;
        R[13] = addr;
        for(int i = 0; i < 8; i++) {
            if(list & (1 << i)) { Write32(addr, R[i]); addr += 4; }
        }
        if(R14) { Write32(addr, R[14]); }
    }
}

void ARM::THUMB_MultipleTransfer(u16 instr) {
    bool L  = (instr >> 11) & 1;
    u32 Rb  = (instr >> 8) & 7;
    u8  list = instr & 0xFF;
    u32 addr = R[Rb];

    for(int i = 0; i < 8; i++) {
        if(list & (1 << i)) {
            if(L) R[i] = Read32(addr);
            else  Write32(addr, R[i]);
            addr += 4;
        }
    }
    if(L && !(list & (1 << Rb))) R[Rb] = addr;
    else if(!L) R[Rb] = addr;
}

void ARM::THUMB_CondBranch(u16 instr) {
    u32 cond = (instr >> 8) & 0xF;
    s32 off  = (s32)(s8)(instr & 0xFF) * 2;
    if(CheckCondition(cond)) R[15] = (R[15] - 2 + off + 2);
}

void ARM::THUMB_SWI(u16 instr) {
    u32 num = instr & 0xFF;
    HLE_SWI(num);
}

void ARM::THUMB_Branch(u16 instr) {
    s32 off = ((s32)((instr & 0x7FF) << 21)) >> 20;
    R[15] = R[15] - 2 + off + 2;
}

void ARM::THUMB_LongBranch(u16 instr) {
    bool H = (instr >> 11) & 1;
    u32 off = instr & 0x7FF;
    if(!H) {
        // First half
        R[14] = R[15] + ((s32)(off << 21) >> 9);
    } else {
        // Second half - BL
        u32 target = R[14] + (off << 1);
        R[14] = (R[15] - 2) | 1;
        if(target & 1) { CPSR |= FLAG_T; R[15] = (target & ~1) + 2; }
        else { CPSR &= ~FLAG_T; R[15] = (target & ~3) + 4; }
    }
}

void ARM::TriggerIRQ() {
    SaveBankedRegs();
    u32 retAddr = R[15] - (IsThumb() ? 0 : 4);
    CPSR &= ~FLAG_T;

    u32 prevCPSR = CPSR;
    SwitchMode(MODE_IRQ);
    SPSR = prevCPSR;
    R[14] = retAddr + 4;
    CPSR |= FLAG_I;

    R[15] = isARM9 ? 0xFFFF0018 + 4 : 0x00000018 + 4;
}

void ARM::TriggerFIQ() {
    SaveBankedRegs();
    u32 prevCPSR = CPSR;
    CPSR &= ~FLAG_T;
    SwitchMode(MODE_FIQ);
    SPSR = prevCPSR;
    R[14] = R[15] + 4;
    CPSR |= FLAG_I | FLAG_F;
    R[15] = isARM9 ? 0xFFFF001C + 4 : 0x0000001C + 4;
}

void ARM::SaveBankedRegs() {
    u32 mode = CPSR & 0x1F;
    switch(mode) {
        case MODE_FIQ: memcpy(R_fiq, R+8, 7*4); break;
        case MODE_SVC: R_svc[0]=R[13]; R_svc[1]=R[14]; break;
        case MODE_ABT: R_abt[0]=R[13]; R_abt[1]=R[14]; break;
        case MODE_IRQ: R_irq[0]=R[13]; R_irq[1]=R[14]; break;
        case MODE_UND: R_und[0]=R[13]; R_und[1]=R[14]; break;
    }
}

void ARM::RestoreBankedRegs() {
    u32 mode = CPSR & 0x1F;
    switch(mode) {
        case MODE_FIQ: memcpy(R+8, R_fiq, 7*4); SPSR = SPSR_fiq; break;
        case MODE_SVC: R[13]=R_svc[0]; R[14]=R_svc[1]; SPSR=SPSR_svc; break;
        case MODE_ABT: R[13]=R_abt[0]; R[14]=R_abt[1]; SPSR=SPSR_abt; break;
        case MODE_IRQ: R[13]=R_irq[0]; R[14]=R_irq[1]; SPSR=SPSR_irq; break;
        case MODE_UND: R[13]=R_und[0]; R[14]=R_und[1]; SPSR=SPSR_und; break;
    }
}

void ARM::SwitchMode(u32 newMode) {
    SaveBankedRegs();
    CPSR = (CPSR & ~0x1F) | (newMode & 0x1F);
    RestoreBankedRegs();
}

// Memory access dispatchers
u8 ARM::Read8(u32 addr) {
    if(isARM9) return nds->memory->ARM9_Read8(addr);
    return nds->memory->ARM7_Read8(addr);
}
u16 ARM::Read16(u32 addr) {
    if(isARM9) return nds->memory->ARM9_Read16(addr);
    return nds->memory->ARM7_Read16(addr);
}
u32 ARM::Read32(u32 addr) {
    if(isARM9) return nds->memory->ARM9_Read32(addr);
    return nds->memory->ARM7_Read32(addr);
}
void ARM::Write8(u32 addr, u8 val) {
    if(isARM9) nds->memory->ARM9_Write8(addr, val);
    else nds->memory->ARM7_Write8(addr, val);
}
void ARM::Write16(u32 addr, u16 val) {
    if(isARM9) nds->memory->ARM9_Write16(addr, val);
    else nds->memory->ARM7_Write16(addr, val);
}
void ARM::Write32(u32 addr, u32 val) {
    if(isARM9) nds->memory->ARM9_Write32(addr, val);
    else nds->memory->ARM7_Write32(addr, val);
}

// HLE BIOS
void ARM::HLE_SWI(u32 num) {
    switch(num) {
        case 0x00: // SoftReset - not needed
            break;
        case 0x03: // WaitByLoop
            R[0] = 0;
            break;
        case 0x04: // IntrWait
            nds->arm9->halted = true;
            break;
        case 0x05: // VBlankIntrWait
            nds->arm9->halted = true;
            break;
        case 0x06: // Halt
            if(isARM9) nds->arm9->halted = true;
            else nds->arm7->halted = true;
            break;
        case 0x08: // Sqrt
            { u64 val = R[0]; u64 sq = 0;
              for(int i=15;i>=0;i--) { if((sq|(1<<i))*(sq|(1<<i))<=val) sq|=(1<<i); }
              R[0] = sq; }
            break;
        case 0x09: // ArcTan2
            R[0] = 0;
            break;
        case 0x0B: // CpuSet
            { u32 src=R[0], dst=R[1], cnt=R[2];
              bool fill=cnt>>24;
              u32 words=cnt&0x1FFFFF;
              if(cnt&(1<<26)) { // 32-bit
                  u32 fillVal = fill ? Read32(src) : 0;
                  for(u32 i=0;i<words;i++) { Write32(dst, fill?fillVal:Read32(src)); src+=4; dst+=4; }
              } else { // 16-bit
                  u16 fillVal = fill ? Read16(src) : 0;
                  for(u32 i=0;i<words;i++) { Write16(dst, fill?fillVal:Read16(src)); src+=2; dst+=2; }
              }}
            break;
        case 0x0C: // CpuFastSet (32-bit)
            { u32 src=R[0], dst=R[1], cnt=R[2];
              bool fill=cnt>>24;
              u32 words=(cnt&0x1FFFFF+7)&~7;
              u32 fillVal = fill ? Read32(src) : 0;
              for(u32 i=0;i<words;i++) { Write32(dst, fill?fillVal:Read32(src)); src+=4; dst+=4; }
            }
            break;
        default:
            break;
    }
}
