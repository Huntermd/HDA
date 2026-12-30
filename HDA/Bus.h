#pragma once
#ifndef BUS_H
#define BUS_H
#include <cstddef>
#include <cstdint>
#include <new>
struct GBA;
struct WaitStates {
	uint8_t sram;
	uint8_t ws0_n;
	uint8_t ws0_s;
	uint8_t ws1_n;
	uint8_t ws1_s;
	uint8_t ws2_n;
	uint8_t ws2_s;
	uint8_t phi;
	uint8_t prefetch;

};
typedef struct gamepak_T {
	uint8_t* gamepak;
	std::size_t size;
}gamepak;
struct ioRegisters {
	// Video
	uint16_t DISPCNT = 0;
	uint16_t DISPSTAT = 0;
	uint16_t VCOUNT = 0;

	uint16_t BG0CNT = 0, BG1CNT = 0, BG2CNT = 0, BG3CNT = 0;

	// DMA3
	uint32_t DMA3SAD = 0;
	uint32_t DMA3DAD = 0;
	uint16_t DMA3CNT_L = 0;
	uint32_t DMA3SAD_L = 0;
	uint16_t DMA3CNT_H = 0;

	// Interrupt system
	uint16_t IE = 0;
	uint16_t IF = 0;
	uint16_t IME = 0;

	// System control
	uint16_t WAITCNT = 0;
	uint8_t POSTFLG = 0;
	

};
typedef struct Bus_T {
	uint8_t* wram;
	gamepak game;
	ioRegisters ioR;
	WaitStates waitSValues;
	int totalCycles = 0;
	uint16_t lastCpuCycles = 0;
	uint32_t lastAddressRead = 0;

}Bus;



bool initBus(Bus *b, const char* file);
void freeBus(Bus* b);
bool loadGamePak(Bus* bus, const char* f);
void ioWrite8(uint32_t address, uint8_t data, GBA* g);
void busWrite8(uint32_t address, uint8_t data, GBA* g);
void busWrite16(uint32_t address, uint16_t data, GBA* g);
void busWrite32(uint32_t address, uint32_t data, GBA* g);
uint8_t busRead8(uint32_t address, GBA* g);
uint16_t busRead16(uint32_t address, GBA* g);
uint32_t busRead32(uint32_t address, GBA* g);
void unitTestIo(GBA* g);
void requestIRQ(GBA* g, uint16_t irqNumber);
void InstructionCycle(GBA* g, int cycles);
bool loadNRTB(GBA* g, const char* f);
void readNRTBHeader(const char* f);
#endif // !BUS_H
