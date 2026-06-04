#include "include/GPU.h"
#include "include/NDS.h"
#include <cstring>
#include <algorithm>
#include <cmath>

// ============ GPU2D ============

GPU2D::GPU2D(NDS* nds, bool isEngineA) : nds(nds), isEngineA(isEngineA) {
    bgVRAM = nullptr; objVRAM = nullptr;
    paletteRAM = nullptr; oamRAM = nullptr;
    Reset();
}

void GPU2D::Reset() {
    DISPCNT = 0;
    memset(BGCNT, 0, sizeof(BGCNT));
    memset(BGHOFS, 0, sizeof(BGHOFS));
    memset(BGVOFS, 0, sizeof(BGVOFS));
    memset(framebuffer, 0, sizeof(framebuffer));
    bg2curX = bg2curY = bg3curX = bg3curY = 0;
    MASTERBRIGHT = 0;
    BLDCNT = BLDALPHA = BLDY = 0;
}

u32 GPU2D::ConvertColor15to32(u16 color15) {
    u8 r = (color15 & 0x1F) << 3;
    u8 g = ((color15 >> 5) & 0x1F) << 3;
    u8 b = ((color15 >> 10) & 0x1F) << 3;
    r |= r >> 5; g |= g >> 5; b |= b >> 5;
    return 0xFF000000 | (b << 16) | (g << 8) | r;
}

void GPU2D::RenderLine(int y) {
    if(!bgVRAM || !paletteRAM) return;

    u32 bgMode = DISPCNT & 7;
    bool display3D = (DISPCNT >> 3) & 1;

    // Clear line buffers
    u32 backdrop = ConvertColor15to32(*(u16*)paletteRAM);
    for(int x = 0; x < NDS_SCREEN_WIDTH; x++) {
        bgLines[0][x] = bgLines[1][x] = bgLines[2][x] = bgLines[3][x] = backdrop | 0xFF000000;
        objLine[x] = 0;
        objPriority[x] = 4;
        objWindow[x] = false;
    }

    // Render BGs based on mode
    switch(bgMode) {
        case 0:
            for(int bg = 3; bg >= 0; bg--)
                if((DISPCNT >> (8+bg)) & 1) RenderBGText(bg, y);
            break;
        case 1:
            if((DISPCNT >> 8) & 1) RenderBGText(0, y);
            if((DISPCNT >> 9) & 1) RenderBGText(1, y);
            if((DISPCNT >> 10) & 1) RenderBGText(2, y);
            if((DISPCNT >> 11) & 1) RenderBGAffine(3, y, false);
            break;
        case 2:
            if((DISPCNT >> 8) & 1) RenderBGText(0, y);
            if((DISPCNT >> 9) & 1) RenderBGText(1, y);
            if((DISPCNT >> 10) & 1) RenderBGAffine(2, y, false);
            if((DISPCNT >> 11) & 1) RenderBGAffine(3, y, false);
            break;
        case 3:
            if((DISPCNT >> 8) & 1) RenderBGText(0, y);
            if((DISPCNT >> 9) & 1) RenderBGText(1, y);
            if((DISPCNT >> 10) & 1) RenderBGText(2, y);
            if((DISPCNT >> 11) & 1) RenderBGBitmap(3, y);
            break;
        case 4:
            if((DISPCNT >> 8) & 1) RenderBGText(0, y);
            if((DISPCNT >> 9) & 1) RenderBGText(1, y);
            if((DISPCNT >> 10) & 1) RenderBGAffine(2, y, false);
            if((DISPCNT >> 11) & 1) RenderBGBitmap(3, y);
            break;
        case 5:
            if((DISPCNT >> 8) & 1) RenderBGText(0, y);
            if((DISPCNT >> 9) & 1) RenderBGText(1, y);
            if((DISPCNT >> 10) & 1) RenderBGAffine(2, y, true);
            if((DISPCNT >> 11) & 1) RenderBGAffine(3, y, true);
            break;
    }

    // Render sprites
    if((DISPCNT >> 12) & 1) RenderOBJ(y);

    // Compose the final line
    ComposeLine(y);

    // Apply master brightness
    int brightness = MASTERBRIGHT & 0x1F;
    if(brightness && (MASTERBRIGHT >> 14)) {
        bool brighten = ((MASTERBRIGHT >> 14) & 3) == 1;
        for(int x = 0; x < NDS_SCREEN_WIDTH; x++) {
            u32 col = framebuffer[y * NDS_SCREEN_WIDTH + x];
            u8 r = col & 0xFF;
            u8 g = (col >> 8) & 0xFF;
            u8 b = (col >> 16) & 0xFF;
            if(brighten) {
                r += ((255 - r) * brightness) >> 4;
                g += ((255 - g) * brightness) >> 4;
                b += ((255 - b) * brightness) >> 4;
            } else {
                r -= (r * brightness) >> 4;
                g -= (g * brightness) >> 4;
                b -= (b * brightness) >> 4;
            }
            framebuffer[y * NDS_SCREEN_WIDTH + x] = 0xFF000000 | (b << 16) | (g << 8) | r;
        }
    }
}

void GPU2D::RenderBGText(int bgNum, int y) {
    if(!bgVRAM || !paletteRAM) return;

    u16 bgcnt = BGCNT[bgNum];
    u8 priority  = bgcnt & 3;
    u8 charBase  = (bgcnt >> 2) & 0xF;
    bool color256 = (bgcnt >> 7) & 1;
    u8 screenBase = (bgcnt >> 8) & 0x1F;
    u8 screenSize = (bgcnt >> 14) & 3;

    int scrollX = BGHOFS[bgNum];
    int scrollY = BGVOFS[bgNum];

    int mapW = (screenSize & 1) ? 512 : 256;
    int mapH = (screenSize & 2) ? 512 : 256;

    int ty = (y + scrollY) & (mapH - 1);
    u32 charBaseAddr = charBase * 0x4000;
    u32 mapBaseAddr  = screenBase * 0x800;

    u8* palPtr = paletteRAM + (isEngineA ? 0 : 0);

    for(int x = 0; x < NDS_SCREEN_WIDTH; x++) {
        int tx = (x + scrollX) & (mapW - 1);

        // Map entry
        int mapTileX = tx >> 3;
        int mapTileY = ty >> 3;
        int mapOff   = ((mapTileY & 31) * 32 + (mapTileX & 31)) * 2;

        // Handle screen blocks
        if(mapTileX >= 32) mapOff += 0x800;
        if(mapTileY >= 32) mapOff += (screenSize & 1) ? 0x1000 : 0x800;

        u16 entry = bgVRAM ? *(u16*)(bgVRAM + mapBaseAddr + mapOff) : 0;
        u16 tileNum  = entry & 0x3FF;
        bool flipX   = (entry >> 10) & 1;
        bool flipY   = (entry >> 11) & 1;
        u8   palNum  = (entry >> 12) & 0xF;

        int px = flipX ? 7 - (tx & 7) : (tx & 7);
        int py = flipY ? 7 - (ty & 7) : (ty & 7);

        u8 colorIdx;
        if(color256) {
            u32 tileAddr = charBaseAddr + tileNum * 64 + py * 8 + px;
            colorIdx = bgVRAM ? bgVRAM[tileAddr] : 0;
            if(!colorIdx) continue;
            bgLines[bgNum][x] = ConvertColor15to32(*(u16*)(palPtr + colorIdx * 2));
        } else {
            u32 tileAddr = charBaseAddr + tileNum * 32 + py * 4 + (px >> 1);
            u8 data = bgVRAM ? bgVRAM[tileAddr] : 0;
            colorIdx = (px & 1) ? (data >> 4) : (data & 0xF);
            if(!colorIdx) continue;
            bgLines[bgNum][x] = ConvertColor15to32(*(u16*)(palPtr + palNum * 32 + colorIdx * 2));
        }
    }
}

void GPU2D::RenderBGAffine(int bgNum, int y, bool extended) {
    if(!bgVRAM || !paletteRAM) return;

    u16 bgcnt = BGCNT[bgNum];
    u8 charBase  = (bgcnt >> 2) & 0xF;
    u8 screenBase = (bgcnt >> 8) & 0x1F;
    u8 screenSize = (bgcnt >> 14) & 3;
    bool wrap = (bgcnt >> 13) & 1;
    bool color256 = (bgcnt >> 7) & 1;

    static const int sizes[] = {128, 256, 512, 1024};
    int mapSize = sizes[screenSize];

    s32 pa = (bgNum == 2) ? (s16)BG2PA : (s16)BG3PA;
    s32 pb = (bgNum == 2) ? (s16)BG2PB : (s16)BG3PB;
    s32 curX = (bgNum == 2) ? bg2curX : bg3curX;
    s32 curY = (bgNum == 2) ? bg2curY : bg3curY;

    u32 charBaseAddr = charBase * 0x4000;
    u32 mapBaseAddr  = screenBase * 0x800;

    for(int x = 0; x < NDS_SCREEN_WIDTH; x++) {
        s32 tx = curX >> 8;
        s32 ty = curY >> 8;

        if(wrap) {
            tx &= mapSize - 1;
            ty &= mapSize - 1;
        } else if(tx < 0 || tx >= mapSize || ty < 0 || ty >= mapSize) {
            curX += pa; curY += pb;
            continue;
        }

        int tileX = tx >> 3;
        int tileY = ty >> 3;
        int px = tx & 7;
        int py = ty & 7;

        if(extended && color256) {
            // Extended affine with 16-bit tiles
            int mapOff = (tileY * (mapSize >> 3) + tileX) * 2;
            u16 entry = bgVRAM ? *(u16*)(bgVRAM + mapBaseAddr + mapOff) : 0;
            u16 tileNum = entry & 0x3FF;
            bool flipX = (entry >> 10) & 1;
            bool flipY = (entry >> 11) & 1;
            u8 palNum = (entry >> 12) & 0xF;
            if(flipX) px = 7 - px;
            if(flipY) py = 7 - py;
            u32 tileAddr = charBaseAddr + tileNum * 64 + py * 8 + px;
            u8 ci = bgVRAM ? bgVRAM[tileAddr] : 0;
            if(ci) bgLines[bgNum][x] = ConvertColor15to32(*(u16*)(paletteRAM + palNum*512 + ci*2));
        } else {
            // Regular affine (256-color, 8bpp tiles)
            int mapOff = tileY * (mapSize >> 3) + tileX;
            u8 tileNum = bgVRAM ? bgVRAM[mapBaseAddr + mapOff] : 0;
            u32 tileAddr = charBaseAddr + tileNum * 64 + py * 8 + px;
            u8 ci = bgVRAM ? bgVRAM[tileAddr] : 0;
            if(ci) bgLines[bgNum][x] = ConvertColor15to32(*(u16*)(paletteRAM + ci*2));
        }

        curX += pa;
        curY += pb;
    }

    // Advance reference point
    if(bgNum == 2) { bg2curX += (s16)BG2PC; bg2curY += (s16)BG2PD; }
    else           { bg3curX += (s16)BG3PC; bg3curY += (s16)BG3PD; }
}

void GPU2D::RenderBGBitmap(int bgNum, int y) {
    if(!bgVRAM) return;

    u16 bgcnt = BGCNT[bgNum];
    u8 screenBase = (bgcnt >> 8) & 0x1F;
    u8 screenSize = (bgcnt >> 14) & 3;
    bool direct = (bgcnt >> 2) & 1;  // Direct color

    s32 curX = (bgNum == 2) ? bg2curX : bg3curX;
    s32 curY = (bgNum == 2) ? bg2curY : bg3curY;
    s32 pa = (bgNum == 2) ? (s16)BG2PA : (s16)BG3PA;
    s32 pb = (bgNum == 2) ? (s16)BG2PB : (s16)BG3PB;

    int w = (screenSize & 1) ? 256 : 256;
    int h = (screenSize & 2) ? 256 : 256;
    if(screenSize == 1) { w = 256; h = 256; }
    else if(screenSize == 2) { w = 128; h = 128; }

    u32 baseAddr = screenBase * 0x4000;

    for(int x = 0; x < NDS_SCREEN_WIDTH; x++) {
        s32 tx = curX >> 8;
        s32 ty = curY >> 8;

        if(tx >= 0 && tx < w && ty >= 0 && ty < h) {
            if(direct) {
                u16 col = bgVRAM ? *(u16*)(bgVRAM + baseAddr + (ty*w + tx)*2) : 0;
                if(col & 0x8000)
                    bgLines[bgNum][x] = ConvertColor15to32(col);
            } else {
                u8 ci = bgVRAM ? bgVRAM[baseAddr + ty*w + tx] : 0;
                if(ci && paletteRAM)
                    bgLines[bgNum][x] = ConvertColor15to32(*(u16*)(paletteRAM + ci*2));
            }
        }

        curX += pa;
        curY += pb;
    }

    if(bgNum == 2) { bg2curX += (s16)BG2PC; bg2curY += (s16)BG2PD; }
    else           { bg3curX += (s16)BG3PC; bg3curY += (s16)BG3PD; }
}

void GPU2D::RenderOBJ(int y) {
    if(!objVRAM || !paletteRAM || !oamRAM) return;

    static const u8 objSizes[4][4][2] = {
        {{8,8},{16,8},{8,16},{8,8}},     // Shape 0 (square)
        {{16,16},{32,8},{8,32},{16,16}},  // Shape 1 (wide)
        {{32,32},{32,16},{16,32},{32,32}}, // Shape 2
        {{64,64},{64,32},{32,64},{64,64}}, // Shape 3 (large)
    };
    static const u8 sizeIdx[3][4] = {{0,1,2,3},{1,2,2,3},{0,0,1,2}};

    for(int i = 127; i >= 0; i--) {
        u16 attr0 = *(u16*)(oamRAM + i*8 + 0);
        u16 attr1 = *(u16*)(oamRAM + i*8 + 2);
        u16 attr2 = *(u16*)(oamRAM + i*8 + 4);

        if((attr0 >> 8) & 3) continue;  // Rotation mode check (0=no rotate/scale, disabled)
        bool disabled = ((attr0 >> 8) & 3) == 2;
        if(disabled) continue;

        u8 shape = (attr0 >> 14) & 3;
        u8 size  = (attr1 >> 14) & 3;
        if(shape == 3) continue;

        u8 si = sizeIdx[shape < 3 ? shape : 0][size];
        int ow = objSizes[si >= 4 ? 0 : si][0][0];
        int oh = objSizes[si >= 4 ? 0 : si][0][1];

        // Get dimensions from table directly
        static const int W[] = {8,16,8,16,32,8,32,32,16,64,32,32,64,64,32,64};
        static const int H[] = {8,8,16,16,8,32,16,32,32,16,64,32,32,64,64,64};
        int wi = (size << 2) | shape;
        if(wi >= 12) continue;
        ow = W[wi]; oh = H[wi];

        int oy = attr0 & 0xFF;
        if(oy > 192) oy -= 256;
        int ox = attr1 & 0x1FF;
        if(ox > 256) ox -= 512;

        if(y < oy || y >= oy + oh) continue;

        bool flipX = (attr1 >> 12) & 1;
        bool flipY = (attr1 >> 13) & 1;
        bool color256 = (attr0 >> 13) & 1;
        u8 priority = (attr2 >> 10) & 3;
        u16 tileBase = attr2 & 0x3FF;
        u8 palNum = (attr2 >> 12) & 0xF;

        int sy = y - oy;
        if(flipY) sy = oh - 1 - sy;

        for(int sx = 0; sx < ow && ox + sx < NDS_SCREEN_WIDTH; sx++) {
            int tx = ox + sx;
            if(tx < 0) continue;

            int px = flipX ? (ow - 1 - sx) : sx;

            u8 ci;
            if(color256) {
                int tileX = px >> 3, tileY = sy >> 3;
                int tilesPerRow = (DISPCNT & (1 << 4)) ? (ow >> 3) : 16;
                u32 tileAddr = (tileBase + tileY * tilesPerRow + tileX) * 32;
                tileAddr += (sy & 7) * 8 + (px & 7);
                ci = objVRAM ? objVRAM[tileAddr & 0x1FFFF] : 0;
                if(!ci) continue;
                objLine[tx] = ConvertColor15to32(*(u16*)(paletteRAM + 0x200 + ci*2));
            } else {
                int tileX = px >> 3, tileY = sy >> 3;
                int tilesPerRow = (DISPCNT & (1 << 4)) ? (ow >> 3) : 32;
                u32 tileAddr = (tileBase + tileY * tilesPerRow * 2 + tileX * 2) * 16;
                tileAddr += (sy & 7) * 4 + ((px & 7) >> 1);
                u8 data = objVRAM ? objVRAM[tileAddr & 0x1FFFF] : 0;
                ci = (px & 1) ? (data >> 4) : (data & 0xF);
                if(!ci) continue;
                objLine[tx] = ConvertColor15to32(*(u16*)(paletteRAM + 0x200 + palNum*32 + ci*2));
            }
            if(priority < objPriority[tx]) {
                objPriority[tx] = priority;
            }
        }
    }
}

void GPU2D::ComposeLine(int y) {
    u32* line = framebuffer + y * NDS_SCREEN_WIDTH;

    // Collect BG priorities
    int bgPriority[4];
    for(int i = 0; i < 4; i++) bgPriority[i] = BGCNT[i] & 3;

    for(int x = 0; x < NDS_SCREEN_WIDTH; x++) {
        u32 pixel = *(u16*)paletteRAM;  // Backdrop
        pixel = ConvertColor15to32(pixel);
        int curPri = 4;

        // Sort BGs by priority
        int order[4] = {0,1,2,3};
        // Simple insertion sort
        for(int i=1;i<4;i++) {
            int key=order[i]; int j=i-1;
            while(j>=0 && bgPriority[order[j]]>bgPriority[key]) { order[j+1]=order[j]; j--; }
            order[j+1]=key;
        }

        // Apply BGs back to front (highest prio last)
        for(int i = 3; i >= 0; i--) {
            int bg = order[i];
            if(!((DISPCNT >> (8+bg)) & 1)) continue;
            if(bgLines[bg][x] & 0xFF000000)
                pixel = bgLines[bg][x];
        }

        // Apply sprites
        if(objLine[x] & 0xFF000000) {
            if(objPriority[x] <= 3) pixel = objLine[x];
        }

        line[x] = pixel;
    }
}

// GPU2D register access
u16 GPU2D::ReadReg16(u32 addr) {
    u32 off = addr & 0x0FFF;
    switch(off) {
        case 0x000: return DISPCNT & 0xFFFF;
        case 0x002: return DISPCNT >> 16;
        case 0x008: return BGCNT[0];
        case 0x00A: return BGCNT[1];
        case 0x00C: return BGCNT[2];
        case 0x00E: return BGCNT[3];
        case 0x010: return BGHOFS[0];
        case 0x012: return BGVOFS[0];
        case 0x014: return BGHOFS[1];
        case 0x016: return BGVOFS[1];
        case 0x018: return BGHOFS[2];
        case 0x01A: return BGVOFS[2];
        case 0x01C: return BGHOFS[3];
        case 0x01E: return BGVOFS[3];
        case 0x050: return BLDCNT;
        case 0x052: return BLDALPHA;
        case 0x054: return BLDY;
        case 0x06C: return MASTERBRIGHT;
    }
    return 0;
}

void GPU2D::WriteReg16(u32 addr, u16 val) {
    u32 off = addr & 0x0FFF;
    switch(off) {
        case 0x000: DISPCNT = (DISPCNT & 0xFFFF0000) | val; break;
        case 0x002: DISPCNT = (DISPCNT & 0x0000FFFF) | ((u32)val << 16); break;
        case 0x008: BGCNT[0] = val; break;
        case 0x00A: BGCNT[1] = val; break;
        case 0x00C: BGCNT[2] = val; break;
        case 0x00E: BGCNT[3] = val; break;
        case 0x010: BGHOFS[0] = val & 0x1FF; break;
        case 0x012: BGVOFS[0] = val & 0x1FF; break;
        case 0x014: BGHOFS[1] = val & 0x1FF; break;
        case 0x016: BGVOFS[1] = val & 0x1FF; break;
        case 0x018: BGHOFS[2] = val & 0x1FF; break;
        case 0x01A: BGVOFS[2] = val & 0x1FF; break;
        case 0x01C: BGHOFS[3] = val & 0x1FF; break;
        case 0x01E: BGVOFS[3] = val & 0x1FF; break;
        case 0x020: BG2PA = val; break;
        case 0x022: BG2PB = val; break;
        case 0x024: BG2PC = val; break;
        case 0x026: BG2PD = val; break;
        case 0x028: BG2X = (BG2X & 0xFFFF0000) | val; bg2curX = (s32)BG2X; break;
        case 0x02A: BG2X = (BG2X & 0x0000FFFF) | ((u32)val << 16); bg2curX = (s32)(BG2X << 4) >> 4; break;
        case 0x02C: BG2Y = (BG2Y & 0xFFFF0000) | val; bg2curY = (s32)BG2Y; break;
        case 0x02E: BG2Y = (BG2Y & 0x0000FFFF) | ((u32)val << 16); bg2curY = (s32)(BG2Y << 4) >> 4; break;
        case 0x030: BG3PA = val; break;
        case 0x032: BG3PB = val; break;
        case 0x034: BG3PC = val; break;
        case 0x036: BG3PD = val; break;
        case 0x038: BG3X = (BG3X & 0xFFFF0000) | val; bg3curX = (s32)BG3X; break;
        case 0x03A: BG3X = (BG3X & 0x0000FFFF) | ((u32)val << 16); bg3curX = (s32)(BG3X << 4) >> 4; break;
        case 0x03C: BG3Y = (BG3Y & 0xFFFF0000) | val; bg3curY = (s32)BG3Y; break;
        case 0x03E: BG3Y = (BG3Y & 0x0000FFFF) | ((u32)val << 16); bg3curY = (s32)(BG3Y << 4) >> 4; break;
        case 0x040: WIN0H = val; break;
        case 0x042: WIN1H = val; break;
        case 0x044: WIN0V = val; break;
        case 0x046: WIN1V = val; break;
        case 0x048: WININ = val; break;
        case 0x04A: WINOUT = val; break;
        case 0x04C: MOSAIC = val; break;
        case 0x050: BLDCNT = val; break;
        case 0x052: BLDALPHA = val; break;
        case 0x054: BLDY = val; break;
        case 0x06C: MASTERBRIGHT = val; break;
    }
}

u8 GPU2D::ReadReg8(u32 addr) { return ReadReg16(addr & ~1) >> ((addr & 1) * 8); }
u32 GPU2D::ReadReg32(u32 addr) { return ReadReg16(addr) | ((u32)ReadReg16(addr+2) << 16); }
void GPU2D::WriteReg8(u32 addr, u8 val) {
    u16 cur = ReadReg16(addr & ~1);
    if(addr & 1) WriteReg16(addr & ~1, (cur & 0x00FF) | ((u16)val << 8));
    else         WriteReg16(addr & ~1, (cur & 0xFF00) | val);
}
void GPU2D::WriteReg32(u32 addr, u32 val) {
    WriteReg16(addr, val & 0xFFFF);
    WriteReg16(addr+2, val >> 16);
}

// ============ GPU3D (simplified) ============

GPU3D::GPU3D(NDS* nds) : nds(nds) { Reset(); }

void GPU3D::Reset() {
    MatrixLoadIdentity(curProj);
    MatrixLoadIdentity(curPos);
    MatrixLoadIdentity(curVec);
    MatrixLoadIdentity(clipMatrix);
    projSP = posSP = 0;
    vertCount = 0;
    curColor = 0xFFFFFFFF;
    GXSTAT = 0;
    memset(colorBuf, 0, sizeof(colorBuf));
    memset(depthBuf, 0xFF, sizeof(depthBuf));
    vertexBuffer.clear();
    polygonBuffer.clear();
}

void GPU3D::MatrixLoadIdentity(Matrix4x4& m) {
    memset(m.m, 0, sizeof(m.m));
    m.m[0][0] = m.m[1][1] = m.m[2][2] = m.m[3][3] = 0x1000;  // Fixed point 1.0
}

void GPU3D::UpdateClipMatrix() {
    // Clip = Projection * ModelView
    for(int r = 0; r < 4; r++)
        for(int c = 0; c < 4; c++) {
            s64 sum = 0;
            for(int k = 0; k < 4; k++)
                sum += (s64)curProj.m[r][k] * curPos.m[k][c];
            clipMatrix.m[r][c] = sum >> 12;
        }
}

Vertex3D GPU3D::TransformVertex(s32 x, s32 y, s32 z) {
    Vertex3D v;
    s64 cx = (s64)clipMatrix.m[0][0]*x + (s64)clipMatrix.m[0][1]*y +
              (s64)clipMatrix.m[0][2]*z + (s64)clipMatrix.m[0][3]*0x1000;
    s64 cy = (s64)clipMatrix.m[1][0]*x + (s64)clipMatrix.m[1][1]*y +
              (s64)clipMatrix.m[1][2]*z + (s64)clipMatrix.m[1][3]*0x1000;
    s64 cz = (s64)clipMatrix.m[2][0]*x + (s64)clipMatrix.m[2][1]*y +
              (s64)clipMatrix.m[2][2]*z + (s64)clipMatrix.m[2][3]*0x1000;
    s64 cw = (s64)clipMatrix.m[3][0]*x + (s64)clipMatrix.m[3][1]*y +
              (s64)clipMatrix.m[3][2]*z + (s64)clipMatrix.m[3][3]*0x1000;
    v.x = cx >> 12; v.y = cy >> 12; v.z = cz >> 12; v.w = cw >> 12;
    v.color = curColor;
    v.tx = curTexCoord[0]; v.ty = curTexCoord[1];
    return v;
}

void GPU3D::ExecuteCommand(u8 cmd, const u32* params) {
    switch(cmd) {
        case 0x10: // MTX_MODE
            break;
        case 0x15: // MTX_IDENTITY
            if(posSP < 32) MatrixLoadIdentity(curPos);
            UpdateClipMatrix();
            break;
        case 0x16: // MTX_LOAD_4x4
            for(int r = 0; r < 4; r++)
                for(int c = 0; c < 4; c++)
                    curPos.m[r][c] = (s32)params[r*4+c];
            UpdateClipMatrix();
            break;
        case 0x20: // COLOR
            curColor = params[0];
            break;
        case 0x23: // VTX_16
            { s32 x = (s16)(params[0] & 0xFFFF);
              s32 y = (s16)(params[0] >> 16);
              s32 z = (s16)(params[1] & 0xFFFF);
              curVertex = TransformVertex(x, y, z);
              vertexBuffer.push_back(curVertex);
              vertCount++;
            }
            break;
        case 0x24: // VTX_10
            { s32 x = ((s32)(params[0] << 22)) >> 22;
              s32 y = ((s32)(params[0] << 12)) >> 22;
              s32 z = ((s32)(params[0] << 2)) >> 22;
              curVertex = TransformVertex(x*4, y*4, z*4);
              vertexBuffer.push_back(curVertex);
              vertCount++;
            }
            break;
        case 0x40: // BEGIN_VTXS
            curPolyAttr = polyAttr;
            vertexBuffer.clear();
            vertCount = 0;
            break;
        case 0x41: // END_VTXS
            // Build polygons
            { int type = curPolyAttr & 3;
              int step = (type < 2) ? ((type==0) ? 3 : 4) : 1;
              for(int i = 0; i + step <= (int)vertexBuffer.size(); i += step) {
                  Polygon3D poly;
                  poly.numVerts = (type==0 || type==2) ? 3 : 4;
                  for(int j = 0; j < poly.numVerts; j++)
                      poly.verts[j] = vertexBuffer[std::min(i+j, (int)vertexBuffer.size()-1)];
                  poly.attr = curPolyAttr;
                  polygonBuffer.push_back(poly);
              }
            }
            break;
        case 0x29: // POLYGON_ATTR
            polyAttr = params[0];
            break;
        case 0x30: // DIF_AMB (lighting colors - simplified)
            break;
        case 0x31: // SPE_EMI
            break;
        case 0x32: // LIGHT_VECTOR
            break;
        case 0x33: // LIGHT_COLOR
            break;
        case 0x60: // VIEWPORT
            viewportX1 = params[0] & 0xFF;
            viewportY1 = (params[0] >> 8) & 0xFF;
            viewportX2 = (params[0] >> 16) & 0xFF;
            viewportY2 = (params[0] >> 24) & 0xFF;
            break;
        case 0x50: // SWAP_BUFFERS
            RenderFrame();
            break;
    }
}

void GPU3D::RenderFrame() {
    memset(colorBuf, 0, sizeof(colorBuf));
    memset(depthBuf, 0xFF, sizeof(depthBuf));

    for(auto& poly : polygonBuffer) {
        RenderPolygon(poly);
    }
    polygonBuffer.clear();
}

void GPU3D::RenderPolygon(const Polygon3D& poly) {
    // Simple scanline rasterizer
    int n = poly.numVerts;
    if(n < 3) return;

    // Project to screen space
    struct ScreenVert { int x, y; u32 color; s32 w; };
    ScreenVert sv[4];

    int vpW = (viewportX2 - viewportX1) + 1;
    int vpH = (viewportY2 - viewportY1) + 1;

    for(int i = 0; i < n; i++) {
        const Vertex3D& v = poly.verts[i];
        if(v.w == 0) return;
        sv[i].x = viewportX1 + ((v.x + v.w) * vpW) / (2 * v.w);
        sv[i].y = viewportY1 + ((v.y + v.w) * vpH) / (2 * v.w);
        sv[i].w = v.w;
        // Extract color from packed format
        u8 r = (v.color) & 0x1F;
        u8 g = (v.color >> 5) & 0x1F;
        u8 b = (v.color >> 10) & 0x1F;
        sv[i].color = 0xFF000000 | (b << 19) | (g << 11) | (r << 3);
    }

    // Fill triangles (fan for quads)
    int tris = n - 2;
    for(int t = 0; t < tris; t++) {
        ScreenVert& v0 = sv[0];
        ScreenVert& v1 = sv[t+1];
        ScreenVert& v2 = sv[t+2];

        int minY = std::max(0, std::min({v0.y, v1.y, v2.y}));
        int maxY = std::min(NDS_SCREEN_HEIGHT-1, std::max({v0.y, v1.y, v2.y}));

        for(int y = minY; y <= maxY; y++) {
            // Find x intersections at this y
            int xMin = NDS_SCREEN_WIDTH, xMax = -1;
            u32 cMin = v0.color, cMax = v0.color;

            auto edge = [&](ScreenVert& a, ScreenVert& b) {
                if(a.y == b.y) return;
                if(y < std::min(a.y,b.y) || y > std::max(a.y,b.y)) return;
                int x = a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y);
                float t = (float)(y - a.y) / (b.y - a.y);
                u8 r = (u8)((a.color & 0xFF) * (1-t) + (b.color & 0xFF) * t);
                u8 g = (u8)(((a.color>>8) & 0xFF) * (1-t) + ((b.color>>8) & 0xFF) * t);
                u8 bl = (u8)(((a.color>>16) & 0xFF) * (1-t) + ((b.color>>16) & 0xFF) * t);
                u32 c = 0xFF000000 | (bl<<16) | (g<<8) | r;
                if(x < xMin) { xMin = x; cMin = c; }
                if(x > xMax) { xMax = x; cMax = c; }
            };

            edge(v0, v1); edge(v1, v2); edge(v2, v0);

            if(xMin > xMax) continue;
            xMin = std::max(0, xMin);
            xMax = std::min(NDS_SCREEN_WIDTH-1, xMax);

            for(int x = xMin; x <= xMax; x++) {
                float ft = xMax > xMin ? (float)(x - xMin) / (xMax - xMin) : 0;
                u8 r = (u8)((cMin & 0xFF) * (1-ft) + (cMax & 0xFF) * ft);
                u8 g = (u8)(((cMin>>8)&0xFF)*(1-ft) + ((cMax>>8)&0xFF)*ft);
                u8 b = (u8)(((cMin>>16)&0xFF)*(1-ft) + ((cMax>>16)&0xFF)*ft);
                colorBuf[y * NDS_SCREEN_WIDTH + x] = 0xFF000000 | (b<<16) | (g<<8) | r;
            }
        }
    }
}

u32 GPU3D::ReadReg(u32 addr) {
    switch(addr) {
        case 0x04000600: return GXSTAT | (polygonBuffer.size() << 19);
        case 0x04000604: return polygonBuffer.size();
        case 0x04000608: return vertexBuffer.size();
        default: return 0;
    }
}

void GPU3D::WriteReg(u32 addr, u32 val) {
    switch(addr) {
        case 0x04000400: WriteFIFO(val); break;
        case 0x04000600: GXSTAT = val; break;
    }
}

void GPU3D::WriteFIFO(u32 val) {
    // Push to command FIFO
    // Simplified: treat val as direct command
}

// ============ GPU (main controller) ============

GPU::GPU(NDS* nds) : nds(nds), engineA(nds, true), engineB(nds, false), engine3D(nds) {
    Reset();
}

void GPU::Reset() {
    POWCNT = 0x820F;
    VCOUNT = 0;
    DISPSTAT = 0;
    vblankIRQ = hblankIRQ = vcounterIRQ = false;
    currentLine = 0;
    frame3DReady = false;
    engineA.Reset();
    engineB.Reset();
    engine3D.Reset();
    memset(topScreen, 0, sizeof(topScreen));
    memset(bottomScreen, 0, sizeof(bottomScreen));
}

void GPU::StepLine() {
    VCOUNT = currentLine;

    if(currentLine < NDS_SCREEN_HEIGHT) {
        engineA.RenderLine(currentLine);
        engineB.RenderLine(currentLine);
    }
}

void GPU::VBlankStart() {
    DISPSTAT |= 1;
    if(vblankIRQ) {
        nds->RequestIRQ9(NDS::IRQ_VBLANK);
        nds->RequestIRQ7(NDS::IRQ_VBLANK);
    }
}

void GPU::VBlankEnd() {
    DISPSTAT &= ~1;
    VCOUNT = 0;
    currentLine = 0;
    // Reset affine BG reference points
    engineA.bg2curX = (s32)engineA.BG2X;
    engineA.bg2curY = (s32)engineA.BG2Y;
    engineA.bg3curX = (s32)engineA.BG3X;
    engineA.bg3curY = (s32)engineA.BG3Y;
    engineB.bg2curX = (s32)engineB.BG2X;
    engineB.bg2curY = (s32)engineB.BG2Y;
    engineB.bg3curX = (s32)engineB.BG3X;
    engineB.bg3curY = (s32)engineB.BG3Y;
}

void GPU::UpdateScreenPointers() {
    // Determine which engine goes where based on POWCNT
    bool aOnTop = (POWCNT >> 15) & 1;  // LCD swap bit

    GPU2D& topEngine    = aOnTop ? engineA : engineB;
    GPU2D& bottomEngine = aOnTop ? engineB : engineA;

    memcpy(topScreen,    topEngine.framebuffer,    sizeof(topScreen));
    memcpy(bottomScreen, bottomEngine.framebuffer, sizeof(bottomScreen));

    // Overlay 3D on engine A BG0 if using 3D
    if(engineA.DISPCNT & (1 << 3)) {
        for(int y = 0; y < NDS_SCREEN_HEIGHT; y++) {
            for(int x = 0; x < NDS_SCREEN_WIDTH; x++) {
                u32 px3d = engine3D.colorBuf[y * NDS_SCREEN_WIDTH + x];
                if(px3d & 0xFF000000) {
                    topScreen[y * NDS_SCREEN_WIDTH + x] = px3d;
                }
            }
        }
    }
}

u16 GPU::ReadReg16(u32 addr) {
    switch(addr) {
        case 0x04000004: return DISPSTAT;
        case 0x04000006: return VCOUNT;
        case 0x04000304: return POWCNT;
        default:
            if(addr < 0x04001000) return engineA.ReadReg16(addr);
            else return engineB.ReadReg16(addr);
    }
}

void GPU::WriteReg16(u32 addr, u16 val) {
    switch(addr) {
        case 0x04000004:
            DISPSTAT = (DISPSTAT & 7) | (val & ~7);
            vblankIRQ   = (val >> 3) & 1;
            hblankIRQ   = (val >> 4) & 1;
            vcounterIRQ = (val >> 5) & 1;
            vcountSetting = val >> 8;
            break;
        case 0x04000304: POWCNT = val; break;
        default:
            if(addr < 0x04001000) engineA.WriteReg16(addr, val);
            else engineB.WriteReg16(addr, val);
    }
}

u8  GPU::ReadReg8(u32 addr)  { return ReadReg16(addr & ~1) >> ((addr & 1) * 8); }
u32 GPU::ReadReg32(u32 addr) { return ReadReg16(addr) | ((u32)ReadReg16(addr+2) << 16); }
void GPU::WriteReg8(u32 addr, u8 val) {
    u16 cur = ReadReg16(addr & ~1);
    if(addr & 1) WriteReg16(addr & ~1, (cur & 0x00FF) | ((u16)val << 8));
    else         WriteReg16(addr & ~1, (cur & 0xFF00) | val);
}
void GPU::WriteReg32(u32 addr, u32 val) {
    WriteReg16(addr, val & 0xFFFF);
    WriteReg16(addr+2, val >> 16);
}
