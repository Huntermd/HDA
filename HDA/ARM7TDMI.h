#pragma once
#include <cstdint>

struct GBA;


constexpr uint8_t SP = 13;
constexpr uint8_t PC = 15;

#ifndef ADM7TDMI_H
#define ADM7TDMI_H

typedef enum modes {
	USER,
	FIQ,
	IRQ,
	SWI,
	ABORT,
	SYSTEM,
	UNDFIND

}currentMode;
struct Instructions {
	typedef union Size{
		uint32_t armCode;
		uint16_t thumbCode;
		

	}Type;
	Type size;

	


};
typedef struct pipe {
	Instructions data[2];
	int size;

}Pipeline;
typedef struct cpu_t {
	uint32_t Register[16];
	uint32_t RFIQ[7];
	uint32_t RSVC[2];
	uint32_t RABT[2];
	uint32_t RIRQ[2];
	uint32_t RUND[2];
	uint32_t SPSR[5];
	currentMode cMode = SYSTEM;

}Registers;

typedef struct cpsr_t {
	uint8_t N;// Sign Flag
	uint8_t Z;//Zero flag
	uint8_t C; //Carry flag
	uint8_t V; //Overflow flag
	uint8_t Q; // Sticky Overflow
	uint8_t bit26;//Idk
	uint8_t bit25;//Idk
	uint8_t J; //Jazelle mode
	uint8_t bit23;//idk
	uint8_t bit22;
	uint8_t bit21;
	uint8_t bit20;
	uint8_t bit19;
	uint8_t bit18;
	uint8_t bit17;
	uint8_t bit16;
	uint8_t bit15;
	uint8_t bit14;
	uint8_t bit13;
	uint8_t bit12;
	uint8_t bit11;
	uint8_t bit10;
	uint8_t E; //Endian
	uint8_t A;//Abort disable 
	uint8_t I;//IRQ disable
	uint8_t F;//FIQ disable
	uint8_t T; //State Bit
	uint8_t mode4;
	uint8_t mode3;
	uint8_t mode2;
	uint8_t mode1;
	uint8_t mode0;
}CPSR;
void genCPSR(uint8_t cBits, uint8_t TorA, currentMode mode, GBA* g);
void execute32(uint32_t data, GBA* g);
void execute16(uint16_t data, GBA* g);
void printFunc(GBA* g);
void runCycle(GBA* g);
void runNCycles(int n, GBA* g);
void runFrame(GBA* g);
bool initCpu(GBA* g);
void loadCPSR(uint32_t value, GBA* g);
void runBios(GBA* g);



struct ARM7TDMI {

	uint8_t* wram;
	uint8_t* bios;
	bool workedJump = false;
	int instructionCount = 0;
	void generateRegs(uint8_t reg, uint32_t data, bool ifRandom = false);
	
	void loadRegisters(uint32_t r, int index);
	void loadFIQ(uint32_t f, int index);
	void loadSVC(uint32_t s, int index);
	void loadABT(uint32_t s, int index);
	void loadIRQ(uint32_t s, int index);
	void loadUND(uint32_t s, int index);
	void loadSPSR(uint32_t s, int index);
	void loadPipe(uint32_t s, int index);
	
	
	
	
	
	bool refill = false;
	Registers cpuRegisters;
	Pipeline pipe;
	
	CPSR cpsr;

	uint32_t readRegister(uint8_t r);
	void writeRegister(uint32_t data, uint8_t r);
};
bool freeCpu(ARM7TDMI* a);
uint8_t decodeArm(uint32_t o);
uint16_t thumbDecoder(uint16_t o);
void printNRTBOutput(ARM7TDMI* a);

#endif

