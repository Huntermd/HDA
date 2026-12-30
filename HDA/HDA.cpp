// HDA.cpp : Defines the entry point for the application.
//

#include "HDA.h"





using namespace std;

#ifndef HDA_TEST_BUILD
int main(){
	//return runPPUTest() ? 0 : 1;
	//readNRTBHeader();
	
	GBA* gba = new GBA();
	gba->fileName = HDA_SOURCE_DIR "/armwrestler.gba";
	gba->arm = new ARM7TDMI();
	gba->bus = new Bus();
	gba->ppu = new PPU();

	/*
	
	if (initSDL(gba) == -1) {
		return 1;
	}
	
	*/
	
	if (!initState(gba)) { 
		freeMemory(gba);
		delete gba;
		return 1; 
	}
	loadNRTB(gba, HDA_SOURCE_DIR "/NRTB/07_mapped_data.nrtb");
	while (gba->isRunning){
		runCycle(gba);

	}
	if (gba->nrtbEnabled) {
		printNRTBOutput(gba->arm);
}
	//runCycle(gba);
	//runNCycles(20, gba);
	//runBios(gba);
	freeMemory(gba);
	delete gba;
	//ARM7TDMI arm;
	/*
	uint32_t instructionCode = 0;
	char instruction[] = "ADD r0, r1, r2, lsl#0xF";
	instructionCode = encode(instruction);
	arm.generateRegs(1, 5, true);
	arm.generateRegs(2, 7, false);
	arm.genCPSR(0b01000, 0, SYSTEM);
	arm.execute(instructionCode);
	arm.printFunc();
	*/
	//cout << (int)instructionCode << '\n';//100000007
	
	
	return 0;
}
#endif

bool initState(GBA *gba){
	//init cpu
	if (!initTimers(gba))return false;
	if (!initCpu(gba))return false;
	if (!initBus(gba->bus,gba->fileName))return false;
	if (!initPPU(gba->ppu))return false;
	gba->isRunning = true;
	return true;
}

void freeMemory(GBA* gba) {
	if (!freeCpu(gba->arm))return;
	freeBus(gba->bus);
	freePPU(gba->ppu);
	delete gba->arm;
	delete gba->bus;
	delete gba->ppu;
	gba->arm = nullptr;
	gba->bus = nullptr;
	gba->ppu = nullptr;
}

void updateTimerVariable(int timer, uint8_t data, GBA* g){
	const uint16_t prescalerSelections[4] = { 1,64,256,1024 };
	g->timer[timer].preScale = prescalerSelections[data & 3];
	g->timer[timer].enabledIrq = (data >> 6) & 1;
	g->timer[timer].startStop = (data >> 7) & 1;
	g->timer[timer].control = (g->timer[3].control & 0xFF00) | data; return;
}

void tickTimers(GBA* g, int cycles){
	for (int i = 0; i < 4; i++){

		if (!g->timer[i].startStop)continue;

		if (g->timer[i].control & (1 << 2)) {
			continue;
		}

		g->timer[i].cycleAcc += cycles;
		while (g->timer[i].cycleAcc >= g->timer[i].preScale){
			g->timer[i].cycleAcc -= g->timer[i].preScale;
			tickOneTimer(g, i);

		}

	}
}

void tickOneTimer(GBA* g, int num){
	g->timer[num].counter++;

	if (g->timer[num].counter == 0x10000) {
		g->timer[num].counter = g->timer[num].reload;

		if (g->timer[num].enabledIrq) {
			// enable IRQ
			requestIRQ(g, (1 << 3)+num);
		}
		if (num < 3) {
			if (g->timer[num + 1].control & (1 << 2)) {
				tickOneTimer(g, num + 1);
			}
		}
	}
}

bool initTimers(GBA* g) {
	for (int i = 0; i < 4; i++){
		g->timer[i].control = 0;
		g->timer[i].reload = 0;
		g->timer[i].preScale = 1;
		g->timer[i].cycleAcc = 0;
		g->timer[i].enabledIrq = false;
		g->timer[i].startStop = false;
		
	}
	return true;
}

void dma_control_write(GBA* g, uint8_t data, int size, int dmaType){

	if (size == 1) {
		g->dma[dmaType].control = (g->dma[dmaType].control & 0xFF00) | data;
		g->dma[dmaType].dAddControl = (data >> 5) & 3;
	}
	else {
		g->dma[dmaType].control = (g->dma[dmaType].control & 0xFF) | (data<<8);
		g->dma[dmaType].srcAddControl = (g->dma[dmaType].control >> 7) & 3;
		g->dma[dmaType].repeat = (g->dma[dmaType].control >> 9) & 1;
		g->dma[dmaType].transferType = (g->dma[dmaType].control >> 10) & 1;
		g->dma[dmaType].gamePakDRQ = (g->dma[dmaType].control >> 11) & 1;
		g->dma[dmaType].startTiming = (g->dma[dmaType].control >> 12) & 3;
		g->dma[dmaType].dmaIRQ = (g->dma[dmaType].control >> 14) & 1;
		g->dma[dmaType].enable = (g->dma[dmaType].control >> 15) & 1;
	}
}

void dmaRun(GBA* g, int cycles){
	for (int i = 0; i < 4; i++){
		if (!g->dma[i].enable)continue;

		if (!g->dma[i].started) {
			//check start conditon
			if (!check_dma_start_conditon(g, i))continue;
			g->dma[i].started = true;
		}

		perform_dma_transfer(g, i);

		g->dma[i].wordCount--;

		if (g->dma[i].wordCount == 0) {
			g->dma[i].enable = false;

			if (g->dma[i].dmaIRQ) {
				requestIRQ(g, (1<<8) + i);
			}
		}

		break;
	}
}

bool check_dma_start_conditon(GBA* g, int i){
	switch (g->dma[i].startTiming) {
	case 0: {
		return true;
	}
	}
	return false;
}

void perform_dma_transfer(GBA* g, int i){
	if (g->dma[i].transferType) {
		uint32_t data = busRead32(g->dma[i].srcAddress, g);
		busWrite32(g->dma[i].destAddress, data, g);
		if (g->dma[i].srcAddControl) {
			g->dma[i].srcAddress -=4;
		}
		else {
			if (g->dma[i].srcAddControl == 3) {
				g->dma[i].srcAddress += 4;
			}
			else {
				g->dma[i].srcAddress += 4;
			}
		}
		if (g->dma[i].dAddControl) {
			g->dma[i].destAddress -= 4;
		}
		else {
			if (g->dma[i].dAddControl == 3) {
				g->dma[i].destAddress += 4;
			}
			else {
				g->dma[i].destAddress += 4;
			}
		}


	}
	else {
		uint16_t data = busRead16(g->dma[i].srcAddress, g);
		busWrite16(g->dma[i].destAddress, data, g);
		if (g->dma[i].srcAddControl) {
			g->dma[i].srcAddress -= 2;
		}
		else {
			if (g->dma[i].srcAddControl == 3) {
				g->dma[i].srcAddress += 2;
			}
			else {
				g->dma[i].srcAddress += 2;
			}
		}
		if (g->dma[i].dAddControl) {
			g->dma[i].destAddress -= 2;
		}
		else {
			if (g->dma[i].dAddControl == 3) {
				g->dma[i].destAddress += 2;
			}
			else {
				g->dma[i].destAddress += 2;
			}
		}

	}
}

void drawFrame(GBA* g){

}

/*

int initSDL(GBA* g){

	g->video->window = SDL_CreateWindow("HDA", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 720, 480, SDL_WINDOW_SHOWN);
	if (g->video->window == NULL)
	{

		SDL_Quit();
		return -1;
	}
	g->video->render = SDL_CreateRenderer(window, -1, 0); // what renders the new pixels to screen

	if (g->video->render == NULL) {

		SDL_Quit();
		return -1;
	}
	SDL_RenderSetLogicalSize(render, 720, 480);
	g->video->sdlTexture = SDL_CreateTexture(render,
		SDL_PIXELFORMAT_BGR555,
		SDL_TEXTUREACCESS_STREAMING,
		240, 160);
	return 0;
}



*/


