#pragma once
#include "Types.h"
#include <array>
#include <vector>

class NDS;

// BG modes
#define BG_MODE_TEXT    0
#define BG_MODE_AFFINE  2
#define BG_MODE_BITMAP  3

// OBJ shapes
struct OAM_Entry {
    u16 attr0, attr1, attr2;
};

// BG control
struct BGControl {
    u8  priority;
    u8  charBase;    // 16KB units
    bool mosaic;
    bool colorMode;  // 0=16/16, 1=256/1
    u8  screenBase;  // 2KB units
    bool affineWrap;
    u8  screenSize;
    u16 raw;
};

struct BGAffine {
    s32 refX, refY;     // Reference point
    s16 pa, pb, pc, pd; // Matrix
    s32 curX, curY;     // Current position
};

// GPU 2D engine
class GPU2D {
public:
    NDS* nds;
    bool isEngineA;  // true=Engine A (main), false=Engine B (sub)

    // I/O registers
    u16 DISPCNT;
    u16 BGCNT[4];
    u16 BGHOFS[4], BGVOFS[4];
    u16 BG2PA, BG2PB, BG2PC, BG2PD;
    u32 BG2X, BG2Y;
    u16 BG3PA, BG3PB, BG3PC, BG3PD;
    u32 BG3X, BG3Y;
    u16 WIN0H, WIN0V, WIN1H, WIN1V;
    u16 WININ, WINOUT;
    u16 MOSAIC;
    u16 BLDCNT, BLDALPHA, BLDY;
    u16 MASTERBRIGHT;

    // Affine current positions
    s32 bg2curX, bg2curY;
    s32 bg3curX, bg3curY;

    // VRAM pointers (set by memory mapper)
    u8* bgVRAM;
    u8* objVRAM;
    u8* paletteRAM;
    u8* oamRAM;

    // Output
    u32 framebuffer[NDS_SCREEN_WIDTH * NDS_SCREEN_HEIGHT];

    // Line buffer
    u32 bgLines[4][NDS_SCREEN_WIDTH];
    u32 objLine[NDS_SCREEN_WIDTH];
    u8  objPriority[NDS_SCREEN_WIDTH];
    bool objWindow[NDS_SCREEN_WIDTH];

    GPU2D(NDS* nds, bool isEngineA);
    void Reset();
    void RenderLine(int y);
    void RenderBGText(int bgNum, int y);
    void RenderBGAffine(int bgNum, int y, bool extended);
    void RenderBGBitmap(int bgNum, int y);
    void RenderOBJ(int y);
    void ComposeLine(int y);

    u8  ReadReg8(u32 addr);
    u16 ReadReg16(u32 addr);
    u32 ReadReg32(u32 addr);
    void WriteReg8(u32 addr, u8 val);
    void WriteReg16(u32 addr, u16 val);
    void WriteReg32(u32 addr, u32 val);

    // Helpers
    u32 ConvertColor15to32(u16 color15);
    void BlendColors(u32& dst, u32 src);
};

// Simple 3D vertex
struct Vertex3D {
    s32 x, y, z, w;
    u32 color;
    s16 tx, ty;
};

// Polygon types
enum PolyType { POLY_TRIANGLE=0, POLY_QUAD=1, POLY_TRIANGLE_STRIP=2, POLY_QUAD_STRIP=3 };

struct Polygon3D {
    Vertex3D verts[4];
    int numVerts;
    u32 attr;
    u8  texFormat;
    u32 texParam;
    u32 texPalette;
};

// GPU 3D engine
class GPU3D {
public:
    NDS* nds;

    // Command FIFO
    struct GXCmd { u8 cmd; u32 params[32]; int paramCount; };
    std::vector<GXCmd> cmdFIFO;
    std::vector<GXCmd> cmdPIPE;

    // Matrix stacks
    struct Matrix4x4 { s32 m[4][4]; };
    Matrix4x4 projStack[2];
    Matrix4x4 posStack[32];
    Matrix4x4 vecStack[32];
    Matrix4x4 texMatrix;
    int projSP, posSP;

    Matrix4x4 curProj, curPos, curVec;
    Matrix4x4 clipMatrix;   // proj * pos

    // Vertex buffer
    std::vector<Vertex3D> vertexBuffer;
    std::vector<Polygon3D> polygonBuffer;
    Vertex3D curVertex;
    Polygon3D curPoly;
    int vertCount;

    // Current state
    u32 curColor;
    s16 curTexCoord[2];
    u32 texParam, texPalette;
    u32 polyAttr, curPolyAttr;
    u8  viewportX1, viewportY1, viewportX2, viewportY2;

    // Rendering
    u32 colorBuf[NDS_SCREEN_WIDTH * NDS_SCREEN_HEIGHT];
    u32 depthBuf[NDS_SCREEN_WIDTH * NDS_SCREEN_HEIGHT];

    // I/O
    u32 GXSTAT;
    u32 GXFIFO_SIZE;

    GPU3D(NDS* nds);
    void Reset();
    void ExecuteCommand(u8 cmd, const u32* params);
    void RenderFrame();
    void RenderPolygon(const Polygon3D& poly);

    u32 ReadReg(u32 addr);
    void WriteReg(u32 addr, u32 val);
    void WriteFIFO(u32 val);

    void MatrixMultiply(Matrix4x4& a, const Matrix4x4& b);
    void MatrixLoadIdentity(Matrix4x4& m);
    void UpdateClipMatrix();
    Vertex3D TransformVertex(s32 x, s32 y, s32 z);

    // Rasterizer
    void DrawScanline(const Polygon3D& poly, int y, u32* colorOut, u32* depthOut);
};

// Main GPU controller
class GPU {
public:
    NDS* nds;

    GPU2D engineA, engineB;
    GPU3D engine3D;

    // Display control
    u16 POWCNT;
    u8  VCOUNT;
    u16 DISPSTAT;
    bool vblankIRQ, hblankIRQ, vcounterIRQ;
    u8  vcountSetting;

    // Capture
    u32 DISPCAPCNT;
    u8  captureLineDst[NDS_SCREEN_WIDTH * NDS_SCREEN_HEIGHT * 4];

    // Final output buffers (RGBA8888)
    u32 topScreen[NDS_SCREEN_WIDTH * NDS_SCREEN_HEIGHT];    // Engine A or B
    u32 bottomScreen[NDS_SCREEN_WIDTH * NDS_SCREEN_HEIGHT];  // Engine A or B

    int currentLine;
    bool frame3DReady;

    GPU(NDS* nds);
    void Reset();
    void StepLine();    // Called each scanline
    void VBlankStart();
    void VBlankEnd();

    u8  ReadReg8(u32 addr);
    u16 ReadReg16(u32 addr);
    u32 ReadReg32(u32 addr);
    void WriteReg8(u32 addr, u8 val);
    void WriteReg16(u32 addr, u16 val);
    void WriteReg32(u32 addr, u32 val);

    void UpdateScreenPointers();
    const u32* GetTopScreen() { return topScreen; }
    const u32* GetBottomScreen() { return bottomScreen; }
};
