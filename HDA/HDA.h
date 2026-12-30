// HDA.h : Include file for standard system include files,
// or project specific include files.

#pragma once

#define SDL_MAIN_HANDLED
#include <iostream>
#include "ARM7TDMI.h"
#include "encoder.h"
#include "Bus.h"
#include "ppu.h"
//#include <SDL2/SDL.h>
// TODO: Reference additional headers your program requires here.
struct videoVariables {
	//SDL_Renderer* render;
	//SDL_Window* window;
	//SDL_Texture* sdlTexture;
	uint16_t *framebuffer;
};
struct Timer {
	uint16_t reload;
	uint16_t counter;
	uint16_t control;
	int preScale;
	int cycleAcc;
	bool enabledIrq;
	bool startStop;

};

struct DMA {
	uint32_t srcAddress = 0;
	uint32_t destAddress = 0;
	uint16_t wordCount = 0;
	uint16_t control = 0;
	uint8_t dAddControl = 0;
	uint8_t srcAddControl = 0;
	uint8_t repeat = 0;
	uint8_t transferType = 0;
	uint8_t startTiming = 0;
	bool gamePakDRQ = false;
	bool dmaIRQ = false;
	bool enable = false;
	bool started = false;

};

 struct GBA {
	ARM7TDMI *arm;
	Bus *bus;
	PPU *ppu;
	Timer timer[4];
	DMA dma[4];
	videoVariables video;
	const char* fileName;
	bool nrtbEnabled = false;
	bool isRunning = false;

};
 

bool initState(GBA *gba);

void freeMemory(GBA* gba);
void updateTimerVariable(int timer, uint8_t data, GBA* g);
void tickTimers(GBA* g, int cycles);
void tickOneTimer(GBA* g, int num);
bool initTimers(GBA* g);
void dma_control_write(GBA* g, uint8_t data, int size,int dmaType);
void dmaRun(GBA* g, int cycles);
bool check_dma_start_conditon(GBA* g, int i);
void perform_dma_transfer(GBA* g, int i);
void drawFrame(GBA* g);
//int initSDL(GBA*g);



