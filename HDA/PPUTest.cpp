#include "HDA.h"
#include "stb_image_write.h"
#include <algorithm>
#include <stdexcept>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>

namespace {
constexpr int width = 240, height = 160, pixels = width * height;
constexpr int clear = -1; // Distinct from opaque black.
using Image = std::vector<int>;

void store16(uint8_t* dst, int value) {
    dst[0] = value & 255;
    dst[1] = (value >> 8) & 255;
}

struct Trial {
    PPU p{};
    GBA gba{};
    std::mt19937 rng;
    int palette[512];
    Image expected = Image(pixels);
    Image priority = Image(pixels, 4);
    int mode, control;

    Trial(unsigned seed, int m) : rng(seed), mode(m), control(m) {
        if (!initPPU(&p)) throw std::bad_alloc();
        gba.ppu = &p;
        for (int i = 0; i < 512; ++i) {
            palette[i] = rng() & 32767;
            store16(p.paletteRam + 2*i, palette[i]);
        }
        std::fill(expected.begin(), expected.end(), palette[0]);
        std::fill_n(p.framebuffer, pixels, 0xffff);
        for (int i = 0; i < 128; ++i) p.oam[8*i+1] = 2;
    }
    ~Trial() { freePPU(&p); }
    Trial(const Trial&) = delete;
    Trial& operator=(const Trial&) = delete;

    void reg(int offset, unsigned value, int bytes = 2) {
        for (int i = 0; i < bytes; ++i)
            ioWrite8(0x04000000 + offset + i, (value >> (8*i)) & 255, &gba);
    }

    // Build the source image in ordinary row order while packing separate GBA tiles.
    Image tiled(int bg, int side, bool affine, bool wrap, int rank) {
        const bool packed = !affine && (rng() & 1);
        const int bank = rng() % 16;
        const int base = (bg & 1) * 16384;
        const int block = (bg & 1) ? 28 : 24;
        const int size = affine ? (side == 256 ? 1 : 0) : (side == 512 ? 3 : 0);
        reg(8 + 2*bg, rank | ((bg & 1) << 2) | (packed ? 0 : 128) |
            (block << 8) | (size << 14) | (affine && wrap ? 0x2000 : 0));
        Image tiles(256 * 64);
        for (int i = 0; i < 256 * 64; ++i) {
            int ix = rng() % (packed ? 16 : 256);
            if (rng() % 5 == 0) ix = 0;
            tiles[i] = ix ? palette[ix + (packed ? bank*16 : 0)] : clear;
            if (packed) p.vram[base + i/2] |= ix << (4*(i%2));
            else p.vram[base + i] = ix;
        }
        Image image(side * side);
        for (int y = 0; y < side; y += 8) {
            for (int x = 0; x < side; x += 8) {
                int id = rng() % 256;
                int flip = affine ? 0 : rng() % 4;
                if (affine) p.vram[block*2048 + (y/8)*(side/8) + x/8] = id;
                else {
                    int screen = block + (y/256)*(side/256) + x/256;
                    int pos = (y/8%32)*32 + x/8%32;
                    store16(p.vram + screen*2048 + 2*pos, id | (flip<<10) | (bank<<12));
                }
                for (int i = 0; i < 64; ++i) {
                    int dx = flip & 1 ? 7-i%8 : i%8;
                    int dy = flip & 2 ? 7-i/8 : i/8;
                    image[(y+dy)*side+x+dx] = tiles[id*64+i];
                }
            }
        }
        return image;
    }

    void background(int bg, bool affine) {
        control |= 256 << bg;
        int rank = rng()%4;
        int w = affine ? 128 : 256;
        if (rng() & 1) w *= 2;
        int h = w;
        bool wrap = false;
        Image source;
        if (mode < 3) {
            wrap = !affine || (rng() & 1);
            source = tiled(bg, w, affine, wrap, rank);
        } else {
            w = mode == 5 ? 160 : 240;
            h = mode == 5 ? 128 : 160;
            reg(12, rank);
            int page = mode != 3 && (rng() & 1) ? 0xa000 : 0;
            if (page) control |= 16;
            source.resize(w*h);
            for (int i = 0; i < w*h; ++i) {
                if (mode == 4) {
                    int ix = rng()%256;
                    source[i] = ix ? palette[ix] : clear;
                    p.vram[page+i] = ix;
                } else {
                    source[i] = rng() & 32767;
                    store16(p.vram + page + 2*i, source[i]);
                }
            }
        }

        // Compute expected samples in floating point from the source, never from VRAM.
        double a=1, b=0, c=0, d=1, ox=0, oy=0;
        if (affine) {
            if (rng()%3) {
                a = d = (int(rng()%9)-4) * 0.5;
                b = (int(rng()%9)-4) * 0.25;
                c = -b;
                ox = w/2 - 120*a - 80*b + int(rng()%33)-16.5;
                oy = h/2 - 120*c - 80*d + int(rng()%33)-16.5;
            }
            int offset = bg == 2 ? 32 : 48;
            for (double coeff : {a,b,c,d}) {
                reg(offset, int(coeff*256));
                offset += 2;
            }
            reg(offset, int(ox*256), 4);
            reg(offset+4, int(oy*256), 4);
        } else {
            ox = rng()%512;
            oy = rng()%512;
            reg(16+4*bg, int(ox));
            reg(18+4*bg, int(oy));
        }
        for (int i=0; i<pixels; ++i) {
            int x=i%width, y=i/width;
            int u=int(std::floor(ox+a*x+b*y)), v=int(std::floor(oy+c*x+d*y));
            if (wrap) { u=(u%w+w)%w; v=(v%h+h)%h; }
            if (u<0 || v<0 || u>=w || v>=h) continue;
            int color = source[v*w+u];
            if (color != clear && rank < priority[i]) {
                expected[i]=color;
                priority[i]=rank;
            }
        }
    }

    void sprite() {
        control |= 0x1000;
        bool linear = rng()&1, packed = rng()&1;
        if (linear) control |= 64;
        int left=int(rng()%264)-28, top=int(rng()%184)-28;
        int rank=rng()%4, bank=rng()%16, flip=rng()%4;
        int base=(mode>=3 ? 512 : 0) + 2*(rng()%192);
        // A quarter-turn about the center exercises signed OBJ matrix entries.
        const bool rotate = (rng()%4 == 0);
        if (rotate) {
            flip = 0;
            store16(p.oam + 14, 256);
            store16(p.oam + 22, -256);
        }
        store16(p.oam, (top&255) | (packed ? 0 : 8192) | (rotate ? 256 : 0));
        store16(p.oam+2, (left&511) | (flip<<12) | 0x8000);
        store16(p.oam+4, base | (rank<<10) | (bank<<12));
        for (int y=0; y<32; ++y) for (int x=0; x<32; ++x) {
            int ix=rng()%(packed ? 16 : 256);
            if (rng()%4==0) ix=0;
            int tileSize=packed ? 32 : 64;
            int addr=65536 + base*32 + (y/8)*(linear ? tileSize*4 : 1024) + x/8*tileSize;
            int pos=(y%8)*8+x%8;
            if (packed) p.vram[addr+pos/2] |= ix << (4*(x%2));
            else p.vram[addr+pos]=ix;
            int sx=left+((flip&1)?31-x:x), sy=top+((flip&2)?31-y:y);
            if (rotate) {
                if (y == 0) continue; // Maps to column 32, outside the OBJ.
                sx = left + 32 - y;
                sy = top + x;
            }
            if (!ix || sx<0 || sy<0 || sx>=width || sy>=height) continue;
            int i=sy*width+sx;
            if (rank<=priority[i]) expected[i]=palette[256+(packed?bank*16:0)+ix];
        }
    }

    void run(int number) {
        if (mode==0) background(0,false);
        if (mode<=1) background(1,false);
        if (mode>=1) background(2,true);
        if (mode==2) background(3,true);
        if (number%3) sprite();
        if (number%4==0) {
            control |= 0x2000;
            int left=rng()%120, right=120+rng()%121;
            int top=rng()%80, bottom=80+rng()%81;
            reg(0x40,left*256+right);
            reg(0x44,top*256+bottom);
            reg(0x48,0x3f);
            reg(0x4a,0);
            for (int i=0; i<pixels; ++i)
                if (i%width<left || i%width>=right || i/width<top || i/width>=bottom)
                    expected[i]=palette[0];
        }
        reg(0,control);
        for (int y=0; y<height; ++y) drawTestScanline(&p,y);
    }

    void saveFailure(unsigned seed, int number) const {
        std::vector<uint8_t> rgb(pixels*3);
        const std::string prefix="ppu-"+std::to_string(seed)+"-"+std::to_string(number);
        for (std::string name : {"expected","actual","diff"}) {
            for (int i=0;i<pixels;++i) {
                int color=name=="expected"?expected[i]:p.framebuffer[i];
                if (name=="diff") color=expected[i]==p.framebuffer[i]?0:31;
                for (int c=0;c<3;++c) rgb[i*3+c]=((color>>(5*c))&31)*255/31;
            }
            auto path=prefix+"-"+name+".png";
            if (!stbi_write_png(path.c_str(),width,height,3,rgb.data(),width*3))
                std::cerr<<"Failed to write "<<path<<'\n';
            else std::cout<<"Saved "<<path<<'\n';
        }
    }
};

unsigned setting(const char* name, unsigned fallback) {
    auto value=std::getenv(name);
    if (!value) return fallback;
    unsigned result;
    auto end=value+std::strlen(value);
    auto parsed=std::from_chars(value,end,result);
    if (parsed.ec!=std::errc{} || parsed.ptr!=end)
        throw std::invalid_argument(std::string("Invalid ")+name);
    return result;
}
}

bool runPPUTest() {
    try {
        unsigned seed = std::getenv("HDA_PPU_SEED") ? setting("HDA_PPU_SEED", 0) : std::random_device{}();
        unsigned rounds=setting("HDA_PPU_ROUNDS",100);
        if (!rounds || rounds>100000) throw std::invalid_argument("Use 1..100000 rounds");
        std::cout<<"Static PPU regression | seed "<<seed<<" | "<<rounds<<" frames per mode\n"
                 <<"Replay with HDA_PPU_SEED="<<seed<<" HDA_PPU_ROUNDS="<<rounds<<std::endl;
        unsigned failures=0;
        uint64_t mismatches=0;
        for (int mode=0; mode<6; ++mode) {
            unsigned failed=0;
            for (unsigned n=0;n<rounds;++n) {
                unsigned number=n*6+mode;
                Trial t(seed+number,mode);
                t.run(n);
                int first=-1, errors=0;
                for (int i=0;i<pixels;++i) {
                    if (t.p.framebuffer[i]==t.expected[i]) continue;
                    if (first<0) first=i;
                    ++errors;
                }
                if (!errors) continue;
                if (!failed) {
                    std::cout<<"FAIL mode "<<mode<<" round "<<n+1<<" at ("<<first%width<<","<<first/width
                             <<") expected 0x"<<std::hex<<t.expected[first]<<" actual 0x"<<t.p.framebuffer[first]
                             <<std::dec<<" | "<<errors<<" pixels differ\n";
                    t.saveFailure(seed,number);
                }
                ++failed;
                mismatches+=errors;
            }
            failures+=failed;
            std::cout<<"Mode "<<mode<<": "<<rounds-failed<<"/"<<rounds<<" passed"<<std::endl;
        }
        std::cout<<(failures?"FAIL":"PASS")<<" | "<<rounds*6-failures<<"/"<<rounds*6
                 <<" frames | "<<mismatches<<" mismatched pixels of "<<uint64_t(rounds)*6*pixels<<std::endl;
        return failures==0;
    } catch (const std::exception& e) {
        std::cerr<<"PPU test aborted: "<<e.what()<<'\n';
        return false;
    }
}
