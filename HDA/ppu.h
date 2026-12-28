#pragma once
#include <cstdint>
#include <vector>

struct GBA;


#ifndef PPU_H
#define PPU_H

enum bgX {
	bg0,
	bg1,
	bg2,
	bg3,
	null
};

struct DISPCNT {
	uint16_t data = 0;
	uint8_t bgMode = 0;
	uint8_t framSelect = 0;
	uint8_t hblankInterval = 0;
	uint8_t obj_Vram_Mapping = 0;
	uint8_t forcedBlank = 0;
	uint8_t BG0 = 0;
	uint8_t BG1 = 0;
	uint8_t BG2 = 0;
	uint8_t BG3 = 0;
	uint8_t OBJ = 0;
	uint8_t window0 = 0;
	uint8_t window1 = 0;
	uint8_t obj_win_display_flag = 0;
};
struct DISPSTAT {
	uint16_t data = 0;
	uint8_t vblankFlag = 0;
	uint8_t hblankFlag = 0;
	uint8_t vCounterFlag = 0;
	uint8_t vblankIRQ = 0;
	uint8_t hblankIRQ = 0;
	uint8_t vCounterIRQ = 0;
	uint8_t vCountSetting = 0;
};

struct BGXCNT {
	uint16_t data = 0;
	uint8_t bgPriority = 0;
	uint8_t charBaseBlock = 0;
	bool mosiac= false;
	bool colorPalette = false;
	uint8_t screenBaseBlock = 0;
	bool bg2Bg3 = false;
	uint8_t screenSize = 0;
};

struct BGXSCROLL {
	uint16_t x=0;
	uint16_t y=0;
};

struct BG {
	BGXSCROLL bgscroll;
	BGXCNT bgxcnt;
	
};
struct WINX {
	uint16_t H=0;
	uint16_t V=0;
};

static const struct { uint8_t w, h; } objSize[4][4] = {
    // Size          0         1         2         3
    /* square */ { {8, 8},  {16, 16}, {32, 32}, {64, 64} },
    /* wide   */ { {16, 8}, {32, 8},  {32, 16}, {64, 32} },
    /* tall   */ { {8, 16}, {8, 32},  {16, 32}, {32, 64} },
    /* invalid*/ { {0, 0},  {0, 0},   {0, 0},   {0, 0}   },
};

struct Sprite {
    int x, y, width, height, baseTile, paletteN;
    bool hflip, vflip, is256color;
    bool hasSprite = false;
    int priority;
    uint8_t objMode = 0;
    bool affine = false;
    bool doubleSize = false;
    uint8_t affineIndex = 0;
    int16_t pa = 256, pb = 0, pc = 0, pd = 256; // Signed 8.8 matrix

    int displayWidth() const { return doubleSize ? width * 2 : width; }
    int displayHeight() const { return doubleSize ? height * 2 : height; }
};

struct ObjPixel {
	bool visible;
	uint16_t color;
	int priority;
	bool semiTransparent;
};


typedef struct ppuT {
	uint8_t* vram = nullptr;
	uint8_t* oam = nullptr;
	uint8_t* paletteRam = nullptr;
	DISPCNT dispcnt;
	DISPSTAT dispstat;
	BG bg[4];

	uint16_t BG2X_H = 0;
	uint16_t BG2X_L = 0;
	uint16_t BG2Y_H = 0;
	uint16_t BG2Y_L = 0;
	uint16_t BG3X_H = 0;
	uint16_t BG3X_L = 0;
	uint16_t BG3Y_H = 0;
	uint16_t BG3Y_L = 0;

	uint16_t BG2PA = 0x0100;
	uint16_t BG2PB = 0;
	uint16_t BG2PC = 0;
	uint16_t BG2PD = 0x0100;

	uint16_t BG3PA = 0x0100;
	uint16_t BG3PB = 0;
	uint16_t BG3PC = 0;
	uint16_t BG3PD = 0x0100;

	WINX win[2];
	uint16_t WININ = 0;
	uint16_t WINOUT = 0;

	uint16_t MOSAIC = 0;

	uint16_t BLDCNT = 0;
	uint16_t BLDALPHA=0;
	uint16_t BLDY=0;

	uint16_t VCOUNT=0;
	uint16_t* framebuffer = nullptr;
	bgX bgPriority[4] = {null,null,null,null};
	int cycles=0;
	int dots=0;
	std::vector<int> visibleSprites;
	
}PPU;

bool initPPU(PPU *p);
void freePPU(PPU *p);
void ppuTick(GBA* g, int val);
void pushBack(uint8_t index, GBA* g);
void runPPUTest();
// sArr must hold 128 sprites. Only the first returned count entries are valid.
int gatherSpritesForScanline(Sprite* sArr, PPU* ppu, int y);
constexpr uint16_t transparentPixel = 0x8000;
constexpr uint16_t transparentOBJ = transparentPixel; // Outside the 15-bit color range.
uint16_t getSpritePixel(PPU* ppu, const Sprite& s, int x, int y);
void drawTestScanline(PPU* p, int y);
void renderMode0Test(PPU* p, int y);
void renderMode1Test(PPU* p, int y);
void renderMode2Test(PPU* p, int y);
void renderMode3Test(PPU* p, int y);
void renderMode4Test(PPU* p, int y);
void renderMode5Test(PPU* p, int y);
#endif