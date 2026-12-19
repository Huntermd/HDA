#include "HDA.h"


#include "ppu.h"


static const int bgSize[4][2] = {
    {256, 256}, // 00
    {512, 256}, // 01
    {256, 512}, // 10
    {512, 512}, // 11
};


void scanlineRender(GBA* g);
void drawOneScanline(GBA* g);
void renderMode0(GBA* g);
void resetScanline(GBA* g);
bool inWindow(uint16_t winH, uint16_t winV, int x, int y);
uint8_t getWindowMask(int x, int y);
ObjPixel getObjPixel(int x, int y, int objIndex);


bool initPPU(PPU *p){
    try {

       p->vram = new uint8_t[96 * 1024];
       p->oam = new uint8_t[1024];
       p->paletteRam = new uint8_t[1024];
        //g->arm->bios = new uint8_t[16 * 1024];
       for (int i = 0; i < 98304; i++){
           p->vram[i] = 0;

       }
        for (int i = 0; i < 1024; i++) {

            p->oam[i] = 0;
            p->paletteRam[i] = 0;

        }
    }
    catch (const std::bad_alloc& e) {
        std::cerr << "File failed to allocate memory" << "\n";
        return false;
    }
	return true;
}

void freePPU(PPU* p){
    delete[] p->vram;
    delete[] p->oam;
    delete[] p->paletteRam;
}

void ppuTick(GBA* g, int val){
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

void pushBack(uint8_t index, GBA* g){
    for (int i = 4; i >=index; i--){
        g->ppu->bgPriority[i + 1] = g->ppu->bgPriority[i];

    }
}



void scanlineRender(GBA* g){
 
}

void drawOneScanline(GBA* g){
    switch (g->ppu->dispcnt.bgMode) {
    case 0: {
        renderMode0(g);
        break;
    }
    }

}

void renderMode0(GBA* g){
    uint16_t y = g->ppu->VCOUNT & 0xF;
    DISPCNT dispcnt = g->ppu->dispcnt;
 

    for (int x = 0; x < 240; x++) {

        bool foundPixel = false;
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

                finalColor = (g->ppu->paletteRam[colorIndex+1] << 8) | g->ppu->paletteRam[colorIndex];
            }
            else {
                int tileAddr = charBase + tileNum * 32;
                uint8_t byte = g->ppu->vram[tileAddr + py * 4 + (px >> 1)];
                colorIndex = (px & 1) ? (byte >> 4) : (byte & 0xF);
                if (colorIndex == 0) continue;
                uint16_t tempAddress = paletteBank * 16 + colorIndex;
                finalColor = (g->ppu->paletteRam[tempAddress + 1] << 8) | g->ppu->paletteRam[tempAddress];
            }

            bestPriority = bgcnt.bgPriority;
            foundPixel = true;
        }

        g->video.framebuffer[y * 240 + x] = finalColor;
    }
}

void resetScanline(GBA* g){
}

bool inWindow(uint16_t winH, uint16_t winV, int x, int y) {
    int left = (winH >> 8) & 0xFF;
    int right = winH & 0xFF;
    int top = (winV >> 8) & 0xFF;
    int bot = winV & 0xFF;

    // Ignore wrapping for now (fine for Pokémon)
    return x >= left && x < right && y >= top && y < bot;
}
uint8_t getWindowMask(int x, int y) {
    

    return 0 & 0x3F;             // Outside window
}

ObjPixel getObjPixel(int x, int y, int objIndex) {
   
    return { true, 0, 0, 0 };
}
