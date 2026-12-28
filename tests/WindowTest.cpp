#include "HDA.h"
#include <cstring>
#include <stdexcept>

int main() {
    PPU p{};
    GBA g{};
    g.ppu = &p;
    if (!initPPU(&p)) return 1;
    auto write = [&](int reg, int value) {
        ioWrite8(0x04000000 + reg, value & 255, &g);
        ioWrite8(0x04000001 + reg, value >> 8, &g);
    };
    auto expect = [&](int x, int y, int color) {
        if (p.framebuffer[y * 240 + x] != color)
            throw std::runtime_error("Window mismatch at " + std::to_string(x) + "," + std::to_string(y) + " DISPCNT " + std::to_string(p.dispcnt.data) + " expected " + std::to_string(color) + " got " + std::to_string(p.framebuffer[y * 240 + x]));
    };
    p.paletteRam[0] = 7;
    p.paletteRam[2] = 9;
    write(0x40, 0x0104);
    write(0x44, 0x0002);
    write(0x4a, 0);
    for (int mode = 0; mode <= 5; ++mode) {
        const int bg = mode < 2 ? 0 : 2;
        write(0, mode | 0x2000 | (0x100 << bg));
        write(8 + bg * 2, 0x0880);
        write(0x48, 1 << bg);
        std::memset(p.vram, 0, 96 * 1024);
        for (int i = 0; i < 8; ++i)
            p.vram[(mode == 3 || mode == 5) ? 2 * i : i] = 1;
        drawTestScanline(&p, 0);
        expect(0, 0, 7);
        expect(1, 0, mode == 3 || mode == 5 ? 1 : 9);
        expect(4, 0, 7);
    }

    // Masking the front background should reveal the lower-priority one.
    write(0, 0x2300);
    write(8, 0x1c80);
    write(10, 0x1d85);
    write(0x48, 2);
    write(0x4a, 1);
    p.vram[0] = p.vram[1] = 1;
    p.vram[0x4001] = 2;
    p.paletteRam[4] = 14;
    drawTestScanline(&p, 0);
    expect(0, 0, 9);
    expect(1, 0, 14);

    // WIN0 wraps both axes. WIN1 overlaps its upper-left section.
    std::memset(p.vram, 0, 96 * 1024);
    write(0, 0x6403);
    write(0x40, (230 << 8) | 10);
    write(0x44, (150 << 8) | 10);
    write(0x42, 20);
    write(0x46, 20);
    write(0x48, 4);
    write(0x4a, 4);
    for (int y = 0; y < 160; ++y) {
        drawTestScanline(&p, y);
        for (int x = 0; x < 240; ++x) {
            bool win0 = (x >= 230 || x < 10) && (y >= 150 || y < 10);
            expect(x, y, !win0 && x < 20 && y < 20 ? 7 : 0);
        }
    }

    // An OBJ window with a transparent hole covers a regular OBJ.
    write(0, 0x9403);
    write(0x4a, 0x0410);
    p.oam[1] = 0x28;
    p.oam[5] = 2;
    p.oam[9] = 0x20;
    p.oam[12] = 2;
    p.oam[13] = 2;
    p.vram[0x14000] = 1;
    p.vram[0x14002] = 1;
    std::memset(p.vram + 0x14040, 2, 8);
    p.paletteRam[516] = 13;
    drawTestScanline(&p, 0);
    expect(0, 0, 0);
    expect(1, 0, 13);
    expect(2, 0, 0);
    write(0, 0xd403); // WIN1 overrides OBJ window
    write(0x42, 1);
    drawTestScanline(&p, 0);
    expect(0, 0, 7);
    expect(2, 0, 0);
    write(0, 0x1403); // All windows disabled
    drawTestScanline(&p, 0);
    expect(0, 0, 13);
    freePPU(&p);
}
