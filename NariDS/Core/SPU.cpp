#include "include/SPU.h"
#include "include/NDS.h"
#include <cstring>
#include <cmath>

const s32 SPU::adpcmTable[89] = {
    7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,
    50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,
    253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,
    1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,
    3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,
    10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,
    29794,32767
};

const s32 SPU::indexTable[8] = {-1,-1,-1,-1,2,4,6,8};

const s16 SPU::psgTable[8][8] = {
    {-0x7FFF,-0x7FFF,-0x7FFF,-0x7FFF,-0x7FFF,-0x7FFF,-0x7FFF,0x7FFF},
    {-0x7FFF,-0x7FFF,-0x7FFF,-0x7FFF,-0x7FFF,-0x7FFF,0x7FFF,0x7FFF},
    {-0x7FFF,-0x7FFF,-0x7FFF,-0x7FFF,-0x7FFF,0x7FFF,0x7FFF,0x7FFF},
    {-0x7FFF,-0x7FFF,-0x7FFF,-0x7FFF,0x7FFF,0x7FFF,0x7FFF,0x7FFF},
    {-0x7FFF,-0x7FFF,-0x7FFF,0x7FFF,0x7FFF,0x7FFF,0x7FFF,-0x7FFF},
    {-0x7FFF,-0x7FFF,0x7FFF,0x7FFF,0x7FFF,0x7FFF,-0x7FFF,-0x7FFF},
    {-0x7FFF,0x7FFF,0x7FFF,0x7FFF,0x7FFF,-0x7FFF,-0x7FFF,-0x7FFF},
    {-0x7FFF,0x7FFF,0x7FFF,0x7FFF,-0x7FFF,-0x7FFF,-0x7FFF,-0x7FFF},
};

SPU::SPU(NDS* nds) : nds(nds) {
    memset(channels, 0, sizeof(channels));
    SOUNDCNT = 0;
    SOUNDBIAS = 0x200;
    bufferPos = 0;
    memset(sampleBuffer, 0, sizeof(sampleBuffer));
}

void SPU::Reset() {
    memset(channels, 0, sizeof(channels));
    SOUNDCNT = SOUNDBIAS = 0;
    bufferPos = 0;
}

void SPU::Step(int cycles) {
    // SPU runs at 32768 Hz, NDS at ~33MHz
    // Generate samples every ~1024 cycles
    static int cycleAcc = 0;
    cycleAcc += cycles;
    while(cycleAcc >= 1024) {
        cycleAcc -= 1024;
        GenerateSample();
    }
}

void SPU::GenerateSample() {
    s32 left = 0, right = 0;
    MixChannels(left, right);

    // Apply bias
    left  = (left  >> 6) + (SOUNDBIAS & 0x3FF) - 0x200;
    right = (right >> 6) + (SOUNDBIAS & 0x3FF) - 0x200;

    left  = std::max(-32768, std::min(32767, left));
    right = std::max(-32768, std::min(32767, right));

    sampleBuffer[bufferPos * 2]     = (s16)left;
    sampleBuffer[bufferPos * 2 + 1] = (s16)right;
    bufferPos++;

    if(bufferPos >= SPU_BUFFER_SIZE) {
        if(audioCallback) audioCallback(sampleBuffer, SPU_BUFFER_SIZE);
        bufferPos = 0;
    }
}

void SPU::MixChannels(s32& leftOut, s32& rightOut) {
    s32 left = 0, right = 0;

    for(int i = 0; i < SPU_NUM_CHANNELS; i++) {
        SPUChannel& ch = channels[i];
        if(!ch.enabled) continue;

        s16 sample = StepChannel(ch);
        s32 vol = ch.volume;
        s32 s = (sample * vol) >> 7;

        // Panning
        s32 pan = ch.panning + 64;
        left  += (s * (128 - pan)) >> 10;
        right += (s * pan) >> 10;
    }

    // Master volume
    s32 masterVol = (SOUNDCNT & 0x7F);
    left  = (left  * masterVol) >> 7;
    right = (right * masterVol) >> 7;

    leftOut  = left;
    rightOut = right;
}

s16 SPU::StepChannel(SPUChannel& ch) {
    // Decrement timer
    ch.timer--;
    if(ch.timer > 0) return ch.lastSample;

    // Reload timer
    ch.timer = 0x10000 - ch.SOUNDTMR;

    s16 sample = 0;
    switch(ch.format) {
        case 0: sample = StepPCM8(ch); break;
        case 1: sample = StepPCM16(ch); break;
        case 2: sample = StepADPCM(ch); break;
        case 3:
            if(ch.volumeDiv >= 14) sample = StepNoise(ch);
            else sample = StepPSG(ch);
            break;
    }

    ch.lastSample = sample;
    return sample;
}

s16 SPU::StepPCM8(SPUChannel& ch) {
    if(ch.curAddr >= ch.endAddr) {
        if(ch.repeat == 1) ch.curAddr = ch.loopAddr;
        else { ch.enabled = false; return 0; }
    }
    s8 sample = nds->memory->ARM7_Read8(ch.curAddr++);
    return (s16)(sample << 8);
}

s16 SPU::StepPCM16(SPUChannel& ch) {
    if(ch.curAddr + 1 >= ch.endAddr) {
        if(ch.repeat == 1) ch.curAddr = ch.loopAddr;
        else { ch.enabled = false; return 0; }
    }
    s16 sample = (s16)nds->memory->ARM7_Read16(ch.curAddr);
    ch.curAddr += 2;
    return sample;
}

s16 SPU::StepADPCM(SPUChannel& ch) {
    u8 nibble;
    if(ch.pos & 1) {
        nibble = nds->memory->ARM7_Read8(ch.curAddr) >> 4;
        ch.curAddr++;
    } else {
        nibble = nds->memory->ARM7_Read8(ch.curAddr) & 0xF;
    }
    ch.pos++;

    // Decode ADPCM nibble
    s32 step = adpcmTable[ch.adpcmIndex];
    s32 diff = step >> 3;
    if(nibble & 4) diff += step;
    if(nibble & 2) diff += step >> 1;
    if(nibble & 1) diff += step >> 2;

    if(nibble & 8) ch.adpcmValue -= diff;
    else           ch.adpcmValue += diff;

    ch.adpcmValue = std::max(-32768, std::min(32767, ch.adpcmValue));
    ch.adpcmIndex += indexTable[nibble & 7];
    ch.adpcmIndex = std::max(0, std::min(88, ch.adpcmIndex));

    if(ch.curAddr >= ch.endAddr) {
        if(ch.repeat == 1) {
            ch.curAddr = ch.loopAddr;
            ch.adpcmValue = ch.adpcmLoopValue;
            ch.adpcmIndex = ch.adpcmLoopIndex;
            ch.pos = 0;
        } else {
            ch.enabled = false;
            return 0;
        }
    }

    return (s16)ch.adpcmValue;
}

s16 SPU::StepPSG(SPUChannel& ch) {
    // PSG square wave
    s16 sample = psgTable[ch.psgDuty][ch.psgX & 7];
    ch.psgX++;
    return sample;
}

s16 SPU::StepNoise(SPUChannel& ch) {
    // Linear feedback shift register noise
    u16 feedback = (ch.psgX ^ (ch.psgX >> 1)) & 1;
    ch.psgX >>= 1;
    ch.psgX |= feedback << 14;
    return (ch.psgX & 1) ? 0x7FFF : -0x7FFF;
}

// SPU I/O registers
u8 SPU::ReadReg8(u32 addr) { return ReadReg16(addr & ~1) >> ((addr & 1) * 8); }
u32 SPU::ReadReg32(u32 addr) { return ReadReg16(addr) | ((u32)ReadReg16(addr + 2) << 16); }

u16 SPU::ReadReg16(u32 addr) {
    int ch = (addr >> 4) & 0xF;
    int reg = addr & 0xF;
    if(ch >= SPU_NUM_CHANNELS) return 0;

    SPUChannel& c = channels[ch];
    switch(reg) {
        case 0x0: return c.SOUNDCNT & 0xFFFF;
        case 0x2: return c.SOUNDCNT >> 16;
        case 0x4: return c.SOUNDSAD & 0xFFFF;
        case 0x6: return c.SOUNDSAD >> 16;
        case 0x8: return c.SOUNDTMR;
        case 0xA: return c.SOUNDPNT;
        case 0xC: return c.SOUNDLEN & 0xFFFF;
        case 0xE: return c.SOUNDLEN >> 16;
    }
    return 0;
}

void SPU::WriteReg16(u32 addr, u16 val) {
    int ch = (addr >> 4) & 0xF;
    int reg = addr & 0xF;
    if(ch >= SPU_NUM_CHANNELS) return;

    SPUChannel& c = channels[ch];
    switch(reg) {
        case 0x0:
            c.SOUNDCNT = (c.SOUNDCNT & 0xFFFF0000) | val;
            c.volume   = val & 0x7F;
            c.volumeDiv = (val >> 8) & 3;
            c.panning  = (s8)((val >> 0) & 0x7F) - 64;
            c.format   = (val >> 13) & 3;
            c.repeat   = (val >> 11) & 3;
            if(!(val & 0x8000) && c.enabled) {
                c.enabled = false;
            }
            break;
        case 0x2:
            c.SOUNDCNT = (c.SOUNDCNT & 0x0000FFFF) | ((u32)val << 16);
            if(val & 0x8000) {
                // Start channel
                c.enabled   = true;
                c.curAddr   = c.SOUNDSAD;
                c.loopAddr  = c.SOUNDSAD + c.SOUNDPNT * 4;
                c.endAddr   = c.SOUNDSAD + (c.SOUNDPNT + c.SOUNDLEN) * 4;
                c.timer     = 0x10000 - c.SOUNDTMR;
                c.pos       = 0;
                if(c.format == 2) {
                    // ADPCM: read header
                    u32 header = nds->memory->ARM7_Read32(c.curAddr);
                    c.adpcmValue = (s16)(header & 0xFFFF);
                    c.adpcmIndex = (header >> 16) & 0x7F;
                    c.curAddr += 4;
                }
            }
            break;
        case 0x4: c.SOUNDSAD = (c.SOUNDSAD & 0xFFFF0000) | val; break;
        case 0x6: c.SOUNDSAD = (c.SOUNDSAD & 0x0000FFFF) | ((u32)val << 16); break;
        case 0x8: c.SOUNDTMR = val; break;
        case 0xA: c.SOUNDPNT = val; break;
        case 0xC: c.SOUNDLEN = (c.SOUNDLEN & 0xFFFF0000) | val; break;
        case 0xE: c.SOUNDLEN = (c.SOUNDLEN & 0x0000FFFF) | ((u32)val << 16); break;
    }
}

void SPU::WriteReg32(u32 addr, u32 val) {
    WriteReg16(addr, val & 0xFFFF);
    WriteReg16(addr + 2, val >> 16);
}
