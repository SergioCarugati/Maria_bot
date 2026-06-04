#pragma once
#include "Types.h"
#include <vector>
#include <functional>

class NDS;

#define SPU_SAMPLE_RATE   32768
#define SPU_NUM_CHANNELS  16
#define SPU_BUFFER_SIZE   512

struct SPUChannel {
    u32 SOUNDCNT;
    u32 SOUNDSAD;   // Source address
    u16 SOUNDTMR;   // Timer
    u16 SOUNDPNT;   // Loop start
    u32 SOUNDLEN;   // Length

    bool enabled;
    u8   format;    // 0=PCM8, 1=PCM16, 2=IMA-ADPCM, 3=PSG/Noise
    u8   repeat;    // 0=manual, 1=loop, 2=one-shot
    u8   volumeDiv;
    u8   volume;
    s8   panning;   // -64 to +63

    // Runtime
    u32  curAddr;
    u32  loopAddr;
    u32  endAddr;
    s32  timer;
    s32  pos;
    s32  loopPos;
    s16  lastSample;

    // ADPCM state
    s32 adpcmValue;
    s32 adpcmIndex;
    s32 adpcmLoopValue;
    s32 adpcmLoopIndex;

    // PSG
    u8  psgDuty;
    u16 psgX;
};

class SPU {
public:
    NDS* nds;

    SPUChannel channels[SPU_NUM_CHANNELS];

    u16 SOUNDCNT;    // Master control
    u16 SOUNDBIAS;

    // Capture
    u8  SNDCAP0CNT, SNDCAP1CNT;
    u32 SNDCAP0DAD, SNDCAP1DAD;
    u16 SNDCAP0LEN, SNDCAP1LEN;

    // Output buffer
    s16 sampleBuffer[SPU_BUFFER_SIZE * 2];  // Stereo
    int bufferPos;

    // Callback for audio output
    std::function<void(const s16*, int)> audioCallback;

    SPU(NDS* nds);
    void Reset();
    void Step(int cycles);
    void GenerateSample();
    void MixChannels(s32& leftOut, s32& rightOut);

    s16 StepChannel(SPUChannel& ch);
    s16 StepPCM8(SPUChannel& ch);
    s16 StepPCM16(SPUChannel& ch);
    s16 StepADPCM(SPUChannel& ch);
    s16 StepPSG(SPUChannel& ch);
    s16 StepNoise(SPUChannel& ch);

    u8  ReadReg8(u32 addr);
    u16 ReadReg16(u32 addr);
    u32 ReadReg32(u32 addr);
    void WriteReg8(u32 addr, u8 val);
    void WriteReg16(u32 addr, u16 val);
    void WriteReg32(u32 addr, u32 val);

    void SetAudioCallback(std::function<void(const s16*, int)> cb) { audioCallback = cb; }

private:
    static const s32 adpcmTable[89];
    static const s32 indexTable[8];
    static const s16 psgTable[8][8];
};
