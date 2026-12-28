#include "HDA.h"
#include "ppu.h"
#include "HDXCore.h"
#include <cstring>


static const int bgSize[4][2] = {
    {256, 256}, // 00
    {512, 256}, // 01
    {256, 512}, // 10
    {512, 512}, // 11
};


void scanlineRender(struct GBA* g);
void drawOneScanline(struct GBA* g);
void renderMode0(struct GBA* g);
void resetScanline(struct GBA* g);




bool initPPU(PPU *p){
    try {

        p->vram = new uint8_t[96 * 1024]{};
        p->oam = new uint8_t[1024]{};
        p->paletteRam = new uint8_t[1024]{};
        p->framebuffer = new uint16_t[240 * 160]{};
    }
    catch (const std::bad_alloc&) {
        freePPU(p);
        p->vram = p->oam = p->paletteRam = nullptr;
        p->framebuffer = nullptr;
        std::cerr << "File failed to allocate memory" << "\n";
        return false;
    }
	return true;
}

void freePPU(PPU* p){
    delete[] p->vram;
    delete[] p->oam;
    delete[] p->paletteRam;
    delete[] p->framebuffer;
}

void ppuTick(struct GBA* g, int val){
    g->ppu->cycles += val;
    while (g->ppu->cycles >= 4) {
        g->ppu->cycles -= 4;
        g->ppu->dots++;
        if ((g->ppu->VCOUNT & 0xF) >= 160) {
            if ((g->ppu->VCOUNT == 160)&& g->ppu->dots == 0) requestIRQ(g, 1 << 0);
            if (g->ppu->dots == 308) {
                g->ppu->dots = 0;
                g->ppu->VCOUNT++;
                if (g->ppu->VCOUNT == 228) {
                    drawFrame(g);
                    g->ppu->VCOUNT = 0;
                    g->ppu->dispstat.data &= ~(1 << 0);

                }
            }
        }
        scanlineRender(g);
    }
}

void pushBack(uint8_t index, struct GBA* g){
    for (int i = 2; i >= index; --i){
        g->ppu->bgPriority[i + 1] = g->ppu->bgPriority[i];

    }
}



void runPPUTest() {
    PPU ppu{};
    std::vector<uint8_t> rgb(240 * 160 * 3);
    if (!initPPU(&ppu)) return;

    GBASystem gbaS;
    if (!gbaS.loadBackground(HDA_SOURCE_DIR "/data/test.png", 0)) {
        std::cerr << "Failed to load test.png\n";
        freePPU(&ppu);
        return;
    }
    gbaS.generateData();
    const GBAOutput& gbaOutput = gbaS.getData();
    std::memcpy(ppu.paletteRam, gbaOutput.paletteRam, sizeof gbaOutput.paletteRam);
    std::memcpy(ppu.oam, gbaOutput.oam, sizeof gbaOutput.oam);
    std::memcpy(ppu.vram, gbaOutput.vram, sizeof gbaOutput.vram);

    // Use the emulator's register decoder to update both raw and decoded fields.
    struct GBA gba{};
    gba.ppu = &ppu;
    for (uint32_t offset = 0; offset < sizeof gbaOutput.registers; ++offset) {
        ioWrite8(0x04000000 + offset, gbaOutput.registers[offset], &gba);
    }

    for (int y = 0; y < 160; ++y) {
        drawTestScanline(&ppu, y);
    }

    // GBA palette colors store red in bits 0-4, green in 5-9 and blue in 10-14.
    for (int i = 0; i < 240 * 160; ++i) {
        const uint16_t color = ppu.framebuffer[i];
        for (int channel = 0; channel < 3; ++channel) {
            const int value = (color >> (channel * 5)) & 31;
            rgb[i * 3 + channel] = static_cast<uint8_t>((value << 3) | (value >> 2));
        }
    }

    freePPU(&ppu);
    if (!stbi_write_png(HDA_SOURCE_DIR "/data/output2.png", 240, 160, 3, rgb.data(), 240 * 3)) {
        std::cerr << "Failed to write " HDA_SOURCE_DIR "/data/output2.png\n";
    }
}

void drawTestScanline(PPU* p, int y){

    switch (p->dispcnt.bgMode) {
    case 0: {
        renderMode0Test(p,y);
        break;
    }
    case 1:
        renderMode1Test(p, y);
        break;
    case 2:
        renderMode2Test(p, y);
        break;
    case 3:
        renderMode3Test(p, y);
        break;
    case 4:
        renderMode4Test(p, y);
        break;
    case 5:
        renderMode5Test(p, y);
        break;
    }
}

// Affine reference coordinates are signed 28-bit values with eight fractional bits.
static int affineReference(uint16_t high, uint16_t low) {
    const int raw = ((high & 0x0FFF) << 16) | low;
    return (raw & 0x08000000) ? raw - 0x10000000 : raw;
}

static int affineStep(uint16_t value) {
    return (value & 0x8000) ? value - 0x10000 : value;
}

int gatherSpritesForScanline(Sprite* sArr, PPU* ppu, int y) {
    if (!sArr || !ppu || !ppu->oam || y < 0 || y >= 160) return 0;

    const auto read16 = [ppu](int offset) -> uint16_t {
        return ppu->oam[offset] | (ppu->oam[offset + 1] << 8);
    };

    int count = 0;
    for (int i = 0; i < 128; ++i) {
        const int base = i * 8;
        const uint16_t attr0 = read16(base);
        const uint16_t attr1 = read16(base + 2);
        const uint16_t attr2 = read16(base + 4);
        // The test harness treats zero-filled entries as unused.
        if (!(attr0 | attr1 | attr2)) continue;

        const bool affine = attr0 & 0x100;
        if (!affine && (attr0 & 0x200)) continue;
        const auto size = objSize[attr0 >> 14][attr1 >> 14];
        if (!size.h) continue;

        Sprite sprite{};
        sprite.objMode = (attr0 >> 10) & 3;
        sprite.affine = affine;
        sprite.doubleSize = affine && (attr0 & 0x200);
        sprite.width = size.w;
        sprite.height = size.h;
        sprite.y = attr0 & 0xff;
        if (((y - sprite.y) & 0xff) >= sprite.displayHeight()) continue;

        sprite.x = attr1 & 0x1ff;
        if (sprite.x >= 256) sprite.x -= 512;
        sprite.is256color = attr0 & 0x2000;
        sprite.baseTile = attr2 & 0x3ff;
        sprite.priority = (attr2 >> 10) & 3;
        sprite.paletteN = attr2 >> 12;
        if (affine) {
            // The fourth halfwords of four consecutive OAM entries form one matrix.
            sprite.affineIndex = (attr1 >> 9) & 31;
            const int matrix = sprite.affineIndex * 32;
            sprite.pa = affineStep(read16(matrix + 6));
            sprite.pb = affineStep(read16(matrix + 14));
            sprite.pc = affineStep(read16(matrix + 22));
            sprite.pd = affineStep(read16(matrix + 30));
        } else {
            sprite.hflip = attr1 & 0x1000;
            sprite.vflip = attr1 & 0x2000;
        }
        sprite.hasSprite = true;
        sArr[count++] = sprite;
    }
    return count;
}

uint16_t getSpritePixel(PPU* ppu, const Sprite& s, int x, int y) {
    int px = (x - s.x) & 511;
    int py = (y - s.y) & 255;
    if (px >= s.displayWidth() || py >= s.displayHeight()) return transparentOBJ;

    if (s.affine) {
        const int dx = px - s.displayWidth() / 2;
        const int dy = py - s.displayHeight() / 2;
        px = ((s.pa * dx + s.pb * dy) >> 8) + s.width / 2;
        py = ((s.pc * dx + s.pd * dy) >> 8) + s.height / 2;
        if (px < 0 || py < 0 || px >= s.width || py >= s.height) return transparentOBJ;
    } else {
        if (s.hflip) px = s.width - 1 - px;
        if (s.vflip) py = s.height - 1 - py;
    }

    const int control = ppu->dispcnt.data;
    const bool linear = control & 0x40;
    const int mode = control & 7;
    // Tile numbers count 32-byte units, including for 64-byte 8bpp tiles.
    const int step = s.is256color ? 2 : 1;
    const int stride = linear ? (s.width / 8) * step : 32;
    const int base = (s.is256color && !linear) ? s.baseTile & ~1 : s.baseTile;
    const int tile = (base + (py / 8) * stride + (px / 8) * step) & 1023;
    const int pixel = (py & 7) * 8 + (px & 7);
    const int offset = (tile * 32 + (s.is256color ? pixel : pixel / 2)) & 0x7fff;
    if (mode >= 3 && mode <= 5 && offset < 0x4000) return transparentOBJ;

    const int byte = ppu->vram[0x10000 + offset];
    const int index = s.is256color ? byte : (byte >> (4 * (px & 1))) & 15;
    if (!index) return transparentOBJ;
    const int bank = s.is256color ? 0 : s.paletteN;
    const int addr = 0x200 + 2 * (bank * 16 + index);
    return (ppu->paletteRam[addr] | (ppu->paletteRam[addr + 1] << 8)) & 0x7fff;
}

static uint16_t readColor(const uint8_t* bytes) {
    return (bytes[0] | (bytes[1] << 8)) & 0x7fff;
}

// Keep one row per enabled BG and per gathered OBJ until composition.
// Bit 15 marks transparency, so an opaque black pixel is still visible.
struct PixelRow {
    uint16_t colors[240];
    int priority;
    int layer; // BLDCNT layer number: BG0..3, OBJ, backdrop
    uint8_t objMode;
};

// Window bounds are start-inclusive and end-exclusive on each axis.
static bool inWindowRange(uint16_t bounds, int pos) {
    const int start = bounds >> 8;
    const int end = bounds & 255;
    return start <= end ? pos >= start && pos < end : pos >= start || pos < end;
}

static uint8_t getWindowMask(const PPU* p, int x, int y, bool objWindow) {
    const int control = p->dispcnt.data;
    if (!(control & 0xe000)) return 0x3f;

    // WIN0 takes precedence over WIN1, then OBJ window, then outside.
    for (int i = 0; i < 2; ++i) {
        if ((control & (0x2000 << i)) && inWindowRange(p->win[i].H, x)
            && inWindowRange(p->win[i].V, y))
            return (p->WININ >> (8 * i)) & 0x3f;
    }
    const bool insideObj = (control & 0x8000) && objWindow;
    return (p->WINOUT >> (insideObj ? 8 : 0)) & 0x3f;
}

struct Scanline {
    bool objWindow[240]{};
    PixelRow backgrounds[4];
    PixelRow objects[128];
    int bgCount = 0;
    int objCount = 0;
    uint16_t backdrop;

    explicit Scanline(const PPU* p) : backdrop(readColor(p->paletteRam)) {}

    PixelRow& addBackground(const PPU* p, int bg) {
        auto& row = backgrounds[bgCount++];
        row.layer = bg;
        row.priority = p->bg[bg].bgxcnt.data & 3;
        row.objMode = 0;
        return row;
    }

    void gatherObjects(PPU* p, int y) {
        if (!(p->dispcnt.data & 0x1000)) return;
        Sprite sprites[128];
        objCount = gatherSpritesForScanline(sprites, p, y);
        for (int i = 0; i < objCount; ++i) {
            const auto& sprite = sprites[i];
            auto& row = objects[i];
            row.layer = 4;
            row.priority = sprite.priority;
            row.objMode = sprite.objMode;
            for (int x = 0; x < 240; ++x) {
                row.colors[x] = getSpritePixel(p, sprite, x, y);
                if (row.objMode == 2 && row.colors[x] != transparentPixel)
                    objWindow[x] = true;
            }
        }
    }

    // Bits 0..4 enable layers. Bit 5 is reserved for the color-effects stage.
    uint16_t compose(int x, uint8_t mask) const {
        const PixelRow* top = nullptr;
        for (int i = 0; i < bgCount; ++i) {
            const auto& bg = backgrounds[i];
            if (!(mask & (1 << bg.layer)) || bg.colors[x] == transparentPixel) continue;
            if (!top || bg.priority < top->priority ||
                (bg.priority == top->priority && bg.layer < top->layer))
                top = &bg;
        }
        if (!(mask & 0x10)) return top ? top->colors[x] : backdrop;
        // OBJ overlap is resolved in OAM order. OBJ wins ties against BG.
        for (int i = 0; i < objCount; ++i) {
            const auto& obj = objects[i];
            if (obj.objMode >= 2 || obj.colors[x] == transparentPixel) continue;
            if (!top || obj.priority <= top->priority) top = &obj;
            break;
        }
        return top ? top->colors[x] : backdrop;
    }

    void finish(PPU* p, int y) {
        gatherObjects(p, y);
        const bool blank = p->dispcnt.data & 0x80;
        for (int x = 0; x < 240; ++x) {
            const uint8_t mask = getWindowMask(p, x, y, objWindow[x]);
            p->framebuffer[y * 240 + x] = blank ? 0x7fff : compose(x, mask);
        }
    }
};

static void renderBitmapTest(PPU* p, int y, int mode) {
    if (y < 0 || y >= 160) return;

    const int width = mode == 5 ? 160 : 240;
    const int height = mode == 5 ? 128 : 160;
    const uint16_t control = p->dispcnt.data;
    const bool bg2Enabled = (control & (1 << 10)) != 0;
    Scanline line(p);
    if (!bg2Enabled) {
        line.finish(p, y);
        return;
    }
    auto& bg = line.addBackground(p, 2);
    // Only modes 4 and 5 have a second framebuffer page.
    const int page = (mode != 3 && (control & (1 << 4))) ? 0xA000 : 0;

    // Static test registers describe the frame origin. Keep subpixel precision
    // across the scanline and clip before converting to integer coordinates.
    int u = affineReference(p->BG2X_H, p->BG2X_L) + y * affineStep(p->BG2PB);
    int v = affineReference(p->BG2Y_H, p->BG2Y_L) + y * affineStep(p->BG2PD);
    const int du = affineStep(p->BG2PA);
    const int dv = affineStep(p->BG2PC);
    for (int x = 0; x < 240; ++x, u += du, v += dv) {
        bg.colors[x] = transparentPixel;
        if (u < 0 || u >= width * 256 || v < 0 || v >= height * 256) continue;
        const int index = (v >> 8) * width + (u >> 8);
        if (mode == 4) {
            const int paletteIndex = p->vram[page + index];
            if (paletteIndex) bg.colors[x] = readColor(p->paletteRam + 2 * paletteIndex);
        } else {
            bg.colors[x] = readColor(p->vram + page + 2 * index);
        }
    }
    line.finish(p, y);
}

void renderMode3Test(PPU* p, int y) {
    renderBitmapTest(p, y, 3);
}

void renderMode4Test(PPU* p, int y) {
    renderBitmapTest(p, y, 4);
}

void renderMode5Test(PPU* p, int y) {
    renderBitmapTest(p, y, 5);
}

static int textPixel(const PPU* p, int bg, int x, int y) {
    const auto& layer = p->bg[bg];
    const int cnt = layer.bgxcnt.data;
    const auto& size = bgSize[cnt >> 14];
    x = (x + layer.bgscroll.x) & (size[0] - 1);
    y = (y + layer.bgscroll.y) & (size[1] - 1);

    // Text maps are arranged in 32x32 tile screen blocks.
    const int block = (y >> 8) * (size[0] >> 8) + (x >> 8);
    const int entry = ((y >> 3) & 31) * 32 + ((x >> 3) & 31);
    const int addr = ((((cnt >> 8) & 31) + block) * 2048 + entry * 2) & 0xffff;
    const int tile = p->vram[addr] | (p->vram[addr + 1] << 8);
    const int px = (x & 7) ^ ((tile & 0x400) ? 7 : 0);
    const int py = (y & 7) ^ ((tile & 0x800) ? 7 : 0);
    const int base = ((cnt >> 2) & 3) * 0x4000;
    const int offset = (tile & 1023) * 64 + py * 8 + px;
    if (cnt & 0x80) return p->vram[(base + offset) & 0xffff];
    const int packed = p->vram[(base + offset / 2) & 0xffff];
    const int index = (packed >> (4 * (px & 1))) & 15;
    return index ? (tile >> 12) * 16 + index : 0;
}

static int affineTilePixel(const PPU* p, int bg, int x, int y) {
    const bool second = bg == 3;
    const int cnt = p->bg[bg].bgxcnt.data;
    const int side = 128 << (cnt >> 14);
    int u = second ? affineReference(p->BG3X_H, p->BG3X_L)
                   : affineReference(p->BG2X_H, p->BG2X_L);
    int v = second ? affineReference(p->BG3Y_H, p->BG3Y_L)
                   : affineReference(p->BG2Y_H, p->BG2Y_L);
    u += x * affineStep(second ? p->BG3PA : p->BG2PA)
       + y * affineStep(second ? p->BG3PB : p->BG2PB);
    v += x * affineStep(second ? p->BG3PC : p->BG2PC)
       + y * affineStep(second ? p->BG3PD : p->BG2PD);
    if (!(cnt & 0x2000) && (u < 0 || v < 0 || u >= side * 256 || v >= side * 256))
        return 0;
    x = (static_cast<unsigned>(u) >> 8) & (side - 1);
    y = (static_cast<unsigned>(v) >> 8) & (side - 1);

    // Affine maps use a linear array of one-byte tile numbers.
    const int map = ((cnt >> 8) & 31) * 2048;
    const int tile = p->vram[(map + (y / 8) * (side / 8) + x / 8) & 0xffff];
    const int base = ((cnt >> 2) & 3) * 0x4000;
    return p->vram[base + tile * 64 + (y & 7) * 8 + (x & 7)];
}

static void renderTiledTest(PPU* p, int y, int mode) {
    if (y < 0 || y >= 160) return;
    const int control = p->dispcnt.data;
    Scanline line(p);
    const int first = mode == 2 ? 2 : 0;
    const int end = mode == 1 ? 3 : 4;
    for (int bg = first; bg < end; ++bg) {
        if (!(control & (0x100 << bg))) continue;
        auto& row = line.addBackground(p, bg);
        for (int x = 0; x < 240; ++x) {
            const int index = (mode != 0 && bg >= 2)
                ? affineTilePixel(p, bg, x, y) : textPixel(p, bg, x, y);
            row.colors[x] = index ? readColor(p->paletteRam + index * 2) : transparentPixel;
        }
    }
    line.finish(p, y);
}

void renderMode0Test(PPU* p, int y) { renderTiledTest(p, y, 0); }
void renderMode1Test(PPU* p, int y) { renderTiledTest(p, y, 1); }
void renderMode2Test(PPU* p, int y) { renderTiledTest(p, y, 2); }

void scanlineRender(struct GBA* g){
 
}

void drawOneScanline(struct GBA* g){
    switch (g->ppu->dispcnt.bgMode) {
    case 0: {
        renderMode0(g);
        break;
    }
    }

}

void renderMode0(struct GBA* g){
    uint16_t y = g->ppu->VCOUNT & 0xF;
    DISPCNT dispcnt = g->ppu->dispcnt;
 

    for (int x = 0; x < 240; x++) {

        uint16_t finalColor = 0; // backdrop color if nothing drawn
        int bestPriority = 4;    // lower is better (0–3)

        // Backdrop color (palette index 0)
        finalColor = (g->ppu->paletteRam[1]<<8) | g->ppu->paletteRam[0];

        // Loop BG0–BG3
        for (int bg = 0; bg < 4; bg++) {

            if (!(dispcnt.data & (1 << bg)))
                continue; // BG disabled

            BGXCNT bgcnt = g->ppu->bg[bg].bgxcnt;

            
            if (bgcnt.bgPriority >= bestPriority)
                continue;

            bool is8bpp = (bgcnt.data >> 7) & 1;
            int charBase = ((bgcnt.data >> 2) & 3) * 0x4000;
            int screenBase = ((bgcnt.data >> 8) & 31) * 0x800;

            int sizeIndex = (bgcnt.data >> 14) & 3;
            int bgWidth = bgSize[sizeIndex][0];
            int bgHeight = bgSize[sizeIndex][1];

            int scrollX = g->ppu->bg[bg].bgscroll.x;
            int scrollY = g->ppu->bg[bg].bgscroll.y;

            int bgX = (x + scrollX) & (bgWidth - 1);
            int bgY = (y + scrollY) & (bgHeight - 1);

            int tileX = bgX >> 3;
            int tileY = bgY >> 3;

            int mapWidth = bgWidth >> 3;
            int mapIndex = tileY * mapWidth + tileX;
            int tileEntryAddress = screenBase + mapIndex * 2;
            uint16_t tileEntry = (g->ppu->vram[tileEntryAddress+1]<<8)|g->ppu->vram[tileEntryAddress];

            int tileNum = tileEntry & 0x3FF;
            bool hflip = (tileEntry >> 10) & 1;
            bool vflip = (tileEntry >> 11) & 1;
            int paletteBank = (tileEntry >> 12) & 0xF;

            int px = bgX & 7;
            int py = bgY & 7;

            if (hflip) px = 7 - px;
            if (vflip) py = 7 - py;

            uint8_t colorIndex = 0;

            if (is8bpp) {
                int tileAddr = charBase + tileNum * 64;
                colorIndex = g->ppu->vram[tileAddr + py * 8 + px];
                if (colorIndex == 0) continue;

                finalColor = (g->ppu->paletteRam[colorIndex * 2 + 1] << 8) | g->ppu->paletteRam[colorIndex * 2];
            }
            else {
                int tileAddr = charBase + tileNum * 32;
                uint8_t byte = g->ppu->vram[tileAddr + py * 4 + (px >> 1)];
                colorIndex = (px & 1) ? (byte >> 4) : (byte & 0xF);
                if (colorIndex == 0) continue;
                const int tempAddress = (paletteBank * 16 + colorIndex) * 2;
                finalColor = (g->ppu->paletteRam[tempAddress + 1] << 8) | g->ppu->paletteRam[tempAddress];
            }

            bestPriority = bgcnt.bgPriority;
        }

        g->video.framebuffer[y * 240 + x] = finalColor;
    }
}

void resetScanline(struct GBA* g){
}
