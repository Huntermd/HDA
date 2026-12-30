#include "Bus.h"
#include "HDA.h"
#include "fstream"
#include "../NRTB/NoRomBinary.h"
#include <cstring>



uint8_t ioRead8(uint32_t address, GBA* g);
uint16_t ioRead16(uint32_t address, GBA* g);
uint32_t ioRead32(uint32_t address, GBA* g);
void ioWrite8(uint32_t address, uint8_t data, GBA* g);
void ioWrite16(uint32_t address, uint16_t data, GBA* g);
void ioWrite32(uint32_t address, uint32_t data, GBA* g);
void setWState(GBA* g);
uint8_t waitValueReturn(GBA* g, bool isSequential,int waitState);

bool initBus(Bus *b,const char* file) {
	try {
		b->wram = new uint8_t[256 * 1024];
		for (int i = 0; i < 262144; i++){
			b->wram[i] = 0;

		}
		if (!loadGamePak(b, file)) {
			std::cerr << "File failed to load Game" << "\n";
			return false;
		}
	}
	catch (const std::bad_alloc& e) {
		std::cerr << "File failed to allocate memory" << "\n";
		return false;
	}
	
	return true;
}
void freeBus(Bus* b){
	delete[] b->wram;
	delete[] b->game.gamepak;
}
bool loadGamePak(Bus* bus, const char* f) {
	//const char* gbaFile = f;
	std::ifstream file(f, std::ios::binary | std::ios::ate);

	if (!file.is_open()) {
		std::cerr << "File failed to open" << "\n";
		return false;
	}
	size_t romSize = file.tellg();
	file.seekg(0);
	try {
		bus->game.gamepak = new uint8_t[romSize];
		file.read(reinterpret_cast<char*>(bus->game.gamepak), romSize);
		bus->game.size = romSize;
	}
	catch (const std::bad_alloc& e) {
		std::cerr << "File failed to allocate memory" << "\n";
		return false;
	}
	file.close();
	return true;
}

void busWrite8(uint32_t address, uint8_t data, GBA* g){
	if (address == 0x03007ffa) {
		int ehy = data;
	}
	
	if (address >= 0x02000000 && address <= 0x0203FFFF) {
		if ((g->bus->ioR.WAITCNT >> 2) & 1) {
			g->bus->totalCycles += 4;
			g->bus->lastCpuCycles += 4;
		}
		else {
			g->bus->totalCycles += 3;
			g->bus->lastCpuCycles += 3;
		}
		g->bus->wram[address - 0x02000000] = data;
	}
	if (address >= 0x03000000 && address <= 0x03007FFF) {
		g->bus->totalCycles++;
		g->bus->lastCpuCycles++;
		g->arm->wram[address - 0x03000000] = data;
	}
	if (address >= 0x04000000 && address <= 0x040003FE) {
		ioWrite8(address, data, g);
	}
	if (address >= 0x0E000000) {
		int hey = 0;
	}
}

void busWrite16(uint32_t address, uint16_t data, GBA* g){
	if (address == 0x03007ffa) {
		int ehy = data;
	}
	
	if (address >= 0x02000000 && address <= 0x0203FFFF) {
		if ((g->bus->ioR.WAITCNT >> 2) & 1) {
			g->bus->totalCycles += 4;
			g->bus->lastCpuCycles += 4;
		}
		else {
			g->bus->totalCycles += 3;
			g->bus->lastCpuCycles += 3;
		}
		g->bus->wram[address - 0x02000000] = data & 0xFF;
		g->bus->wram[(address + 1) - 0x02000000] = (data >> 8) & 0xFF;
	}
	if (address >= 0x03000000 && address <= 0x03007FFF) {
		g->bus->totalCycles++;
		g->bus->lastCpuCycles++;
		g->arm->wram[address - 0x03000000] = data & 0xFF;
		g->arm->wram[(address+1)-0x03000000] = (data >> 8) & 0xFF;
	}
	if (address >= 0x04000000 && address <= 0x040003FE) {
		g->bus->totalCycles++;
		g->bus->lastCpuCycles++;
		ioWrite16(address, data, g);
	}
}

void busWrite32(uint32_t address, uint32_t data, GBA* g){
	if (address == 0x03007ffa) {
		int ehy = data;
	}
	
	if (address >= 0x02000000 && address <= 0x0203FFFF) {
		busWrite16(address, data, g);
		busWrite16(address+2, data>>16, g);
		
	}
	if (address >= 0x03000000 && address <= 0x03007FFF) {
		g->bus->totalCycles++;
		g->bus->lastCpuCycles++;
		g->arm->wram[address - 0x03000000] = data & 0xFF;
		g->arm->wram[(address + 1) - 0x03000000] = (data >> 8) & 0xFF;
		g->arm->wram[(address + 2) - 0x03000000] = (data >> 16) & 0xFF;
		g->arm->wram[(address + 3) - 0x03000000] = (data >> 24) & 0xFF;
	}
	if (address >= 0x04000000 && address <= 0x040003FE) {
		g->bus->totalCycles++;
		g->bus->lastCpuCycles++;
		 ioWrite32(address,data, g);
	}
	
}

uint8_t busRead8(uint32_t address, GBA* g){
	if (address <= 0x00003FFF) {
		g->bus->totalCycles++;
		g->bus->lastCpuCycles++;
		return g->arm->bios[address];
	}
	if (address >= 0x02000000 && address <= 0x0203FFFF) {
		if ((g->bus->ioR.WAITCNT >> 2) & 1) {
			g->bus->totalCycles += 4;
			g->bus->lastCpuCycles += 4;
		}
		else {
			g->bus->totalCycles += 3;
			g->bus->lastCpuCycles += 3;
		}
		return g->bus->wram[address - 0x02000000];
	}
	if (address >= 0x03000000 && address <= 0x03007FFF) {
		g->bus->totalCycles++;
		g->bus->lastCpuCycles++;
		return g->arm->wram[address - 0x03000000];
	}
	if (address >= 0x04000000 && address <= 0x040003FE) {
		g->bus->totalCycles++;
		g->bus->lastCpuCycles++;
		return ioRead8(address, g);
	}
	if (address >= 0x08000000 && address <= 0x09FFFFFF) {
		if (address == g->bus->lastAddressRead + 1) {
			uint8_t cycles = waitValueReturn(g, true, 0);
			g->bus->totalCycles += cycles;
			g->bus->lastCpuCycles += cycles;
			g->bus->lastAddressRead = address;
		}
		else {
			uint8_t cycles = waitValueReturn(g, false, 0);
			g->bus->totalCycles += cycles;
			g->bus->lastCpuCycles += cycles;
			g->bus->lastAddressRead = address;
		}
		uint32_t addressOffset = (address - 0x08000000) % g->bus->game.size;
		return g->bus->game.gamepak[addressOffset];
		
	}
	if (address >= 0x0A000000 && address <= 0x0BFFFFFF) {
		if (address == g->bus->lastAddressRead + 1) {
			uint8_t cycles = waitValueReturn(g, true, 1);
			g->bus->totalCycles += cycles;
			g->bus->lastCpuCycles += cycles;
			g->bus->lastAddressRead = address;
		}
		else {
			uint8_t cycles = waitValueReturn(g, false, 1);
			g->bus->totalCycles += cycles;
			g->bus->lastCpuCycles += cycles;
			g->bus->lastAddressRead = address;
		}
		uint32_t addressOffset = (address - 0x0A000000) % g->bus->game.size;
		return g->bus->game.gamepak[addressOffset];
	}
	if (address >= 0x0C000000 && address <= 0x0DFFFFFF) {
		if (address == g->bus->lastAddressRead + 1) {
			uint8_t cycles = waitValueReturn(g, true, 2);
			g->bus->totalCycles += cycles;
			g->bus->lastCpuCycles += cycles;
			g->bus->lastAddressRead = address;
		}
		else {
			uint8_t cycles = waitValueReturn(g, false, 2);
			g->bus->totalCycles += cycles;
			g->bus->lastCpuCycles += cycles;
			g->bus->lastAddressRead = address;
		}
		uint32_t addressOffset = (address - 0x0C000000) % g->bus->game.size;
		return g->bus->game.gamepak[addressOffset];

	}
	return 0;
}

uint16_t busRead16(uint32_t address, GBA* g){
	if (address <= 0x00003FFF) {
		g->bus->totalCycles++;
		g->bus->lastCpuCycles++;
		uint8_t temp1 = g->arm->bios[address];
		uint8_t temp2 = g->arm->bios[(address + 1)];
		return (temp2 << 8) | temp1;
	}
	if (address >= 0x02000000 && address <= 0x0203FFFF) {
		if ((g->bus->ioR.WAITCNT >> 2) & 1) {
			g->bus->totalCycles+=4;
			g->bus->lastCpuCycles+=4;
		}
		else {
			g->bus->totalCycles += 3;
			g->bus->lastCpuCycles+=3;
		}
		uint8_t temp1 = g->bus->wram[address - 0x02000000];
		uint8_t temp2 = g->bus->wram[(address + 1) - 0x02000000];
		return (temp2<<8) | temp1;
	}
	if (address >= 0x03000000 && address <= 0x03007FFF) {
		g->bus->totalCycles++;
		g->bus->lastCpuCycles++;
		uint8_t temp1 =g->arm->wram[address - 0x03000000];
		uint8_t temp2 =g->arm->wram[(address + 1) - 0x03000000];
		return (temp2<<8) | temp1;
	}
	if (address >= 0x04000000 && address <= 0x040003FE) {
		g->bus->totalCycles++;
		g->bus->lastCpuCycles++;
		return ioRead16(address, g);
	}
	if (address >= 0x08000000 && address <= 0x09FFFFFF) {
		if (address == g->bus->lastAddressRead + 2) {
			uint8_t cycles=  waitValueReturn(g, true, 0);
			g->bus->totalCycles+= cycles;
			g->bus->lastCpuCycles+= cycles;
			g->bus->lastAddressRead = address;
		}
		else {
			uint8_t cycles = waitValueReturn(g, false, 0);
			g->bus->totalCycles += cycles;
			g->bus->lastCpuCycles += cycles;
			g->bus->lastAddressRead = address;
		}
		uint32_t addressOffset = (address - 0x08000000) % g->bus->game.size;
		uint32_t addressOffset2 = ((address+1)-0x08000000) % g->bus->game.size;
		uint8_t temp1 = g->bus->game.gamepak[addressOffset];
		uint8_t temp2 = g->bus->game.gamepak[addressOffset2];
		return (temp2 << 8) | temp1;

	}
	if (address >= 0x0A000000 && address <= 0x0BFFFFFF) {
		if (address == g->bus->lastAddressRead + 2) {
			uint8_t cycles = waitValueReturn(g, true, 1);
			g->bus->totalCycles += cycles;
			g->bus->lastCpuCycles += cycles;
			g->bus->lastAddressRead = address;
		}
		else {
			uint8_t cycles = waitValueReturn(g, false, 1);
			g->bus->totalCycles += cycles;
			g->bus->lastCpuCycles += cycles;
			g->bus->lastAddressRead = address;
		}
		uint32_t addressOffset = (address - 0x0A000000) % g->bus->game.size;
		uint32_t addressOffset2 = ((address+1)-0x0A000000) % g->bus->game.size;
		uint8_t temp1 = g->bus->game.gamepak[addressOffset];
		uint8_t temp2 = g->bus->game.gamepak[addressOffset2];
		return (temp2 << 8) | temp1;
	}
	if (address >= 0x0C000000 && address <= 0x0DFFFFFF) {
		if (address == g->bus->lastAddressRead + 2) {
			uint8_t cycles = waitValueReturn(g, true, 2);
			g->bus->totalCycles += cycles;
			g->bus->lastCpuCycles += cycles;
			g->bus->lastAddressRead = address;
		}
		else {
			uint8_t cycles = waitValueReturn(g, false, 2);
			g->bus->totalCycles += cycles;
			g->bus->lastCpuCycles += cycles;
			g->bus->lastAddressRead = address;
		}
		uint32_t addressOffset = (address - 0x0C000000) % g->bus->game.size;
		uint32_t addressOffset2 = ((address+1)-0x0C000000) % g->bus->game.size;
		uint8_t temp1 = g->bus->game.gamepak[addressOffset];
		uint8_t temp2 = g->bus->game.gamepak[addressOffset2];
		return (temp2 << 8) | temp1;

	}
	return 0;
}

uint32_t busRead32(uint32_t address, GBA* g){
	if (address <= 0x00003FFF) {
		g->bus->totalCycles++;
		g->bus->lastCpuCycles++;
		uint8_t temp1 = g->arm->bios[address];
		uint8_t temp2 = g->arm->bios[(address + 1)];
		uint8_t temp3 = g->arm->bios[(address + 2)];
		uint8_t temp4 = g->arm->bios[(address + 3)];

		return (temp4 << 24) | (temp3 << 16) | (temp2 << 8) | temp1;
		
	}

	if (address >= 0x02000000 && address <= 0x0203FFFF) {
		uint16_t temp5 = busRead16(address, g);
		uint16_t temp6 = busRead16(address+2, g);
		return(temp6 << 16) | temp5;
		
	}
	if (address >= 0x03000000 && address <= 0x03007FFF) {
		g->bus->totalCycles++;
		g->bus->lastCpuCycles++;
		uint8_t temp1 = g->arm->wram[address - 0x03000000];
		uint8_t temp2 = g->arm->wram[(address + 1) - 0x03000000];
		uint8_t temp3 = g->arm->wram[(address + 2) - 0x03000000];
		uint8_t temp4 = g->arm->wram[(address + 3) - 0x03000000];
		return (temp4 << 24) | (temp3 << 16) | (temp2 << 8) | temp1;
	}
	if (address >= 0x04000000 && address <= 0x040003FE) {
		g->bus->totalCycles++;
		g->bus->lastCpuCycles++;
		return ioRead32(address, g);
	}
	if (address >= 0x08000000 && address <= 0x09FFFFFF) {
		uint16_t temp5 = busRead16(address, g);
		uint16_t temp6 = busRead16(address + 2, g);
		return(temp6 << 16) | temp5;

	}
	if (address >= 0x0A000000 && address <= 0x0BFFFFFF) {
		uint16_t temp5 = busRead16(address, g);
		uint16_t temp6 = busRead16(address + 2, g);
		return(temp6 << 16) | temp5;
	}
	if (address >= 0x0C000000 && address <= 0x0DFFFFFF) {
		uint16_t temp5 = busRead16(address, g);
		uint16_t temp6 = busRead16(address + 2, g);
		return(temp6 << 16) | temp5;

	}
	return 0;
}

void unitTestIo(GBA* g){
	const uint32_t base = 0x04000000;
	const uint32_t testData = 0x12345678;
	const uint16_t testData16 = 0x1234;
	ioWrite16(base, testData16, g);
	uint16_t result16 = ioRead16(base, g);
	if (result16 != testData16) {
		std::cout << "16 bit read and write fail\n";
		std::cout << "Result = " << (int)result16 << '\n';
		std::cout << "Excpected = " << (int)testData16 << '\n';
		return;
	}
	ioWrite32(base | 0x0D4, testData, g);
	uint32_t result32 = ioRead32(base | 0x0D4, g);
	if (result32 != testData) {
		std::cout << "32 bit read and write fail\n";
		std::cout << "Result = " << (int)result32 << '\n';
		std::cout << "Excpected = " << (int)testData << '\n';
		return;
	}

}

void requestIRQ(GBA* g, uint16_t irqNumber){
	g->bus->ioR.IF |= irqNumber;
}

void InstructionCycle(GBA* g, int cycles){
	tickTimers(g, cycles);
	ppuTick(g, cycles);
	for (int i = 0; i < cycles; i++){
		dmaRun(g, i);
	}
}


bool loadNRTB(GBA* g, const char* f)
{
	if (!g || !g->arm || !g->bus || !f)
		return false;

	try {
		const auto binary = nrtb::Binary::read(f);
		if (binary.system != nrtb::System::GBA || !binary.cpus.front().enabled) {
			std::cerr << "Expected a GBA test with an enabled ARM7TDMI\n";
			return false;
		}

		const auto& cpu = binary.cpus.front();
		switch (cpu.cpsr & 0x1F) {
		case 0x10: case 0x11: case 0x12: case 0x13:
		case 0x17: case 0x1B: case 0x1F:
			break;
		default:
			std::cerr << "Invalid ARM7TDMI CPU mode\n";
			return false;
		}

		// Check every destination before changing RAM or CPU state.
		const auto destination = [g](const nrtb::MemoryMapping& m) -> uint8_t* {
			if (m.start_address >= 0x02000000 && m.end_address <= 0x02040000 && g->bus->wram)
				return g->bus->wram + (m.start_address - 0x02000000);
			if (m.start_address >= 0x03000000 && m.end_address <= 0x03008000 && g->arm->wram)
				return g->arm->wram + (m.start_address - 0x03000000);
			return nullptr;
		};
		const auto entryType = (cpu.cpsr & 0x20) ? nrtb::InstructionSize::Thumb
												: nrtb::InstructionSize::Arm;
		bool hasEntry = false;
		for (const auto& m : binary.mappings) {
			if (!destination(m)) {
				std::cerr << "NRTB mapping outside allocated EWRAM or IWRAM\n";
				return false;
			}
			if (m.start_address <= cpu.entry_point && cpu.entry_point < m.end_address)
				hasEntry = m.instruction_size == entryType;
		}
		if (!hasEntry) {
			std::cerr << "NRTB entry point requires a matching ARM or Thumb mapping\n";
			return false;
		}

		// Direct copies avoid charging emulated bus cycles during setup.
		for (const auto& m : binary.mappings) {
			std::memcpy(destination(m), binary.payload.data() + m.payload_offset,
						m.end_address - m.start_address);
		}

		loadCPSR(cpu.cpsr, g); // Select the register bank before writing SP.
		g->arm->writeRegister(cpu.stack_pointer, SP);
		g->arm->writeRegister(cpu.entry_point, PC);
		g->arm->pipe = {};
		g->arm->refill = false;
		g->arm->workedJump = false;
		g->arm->instructionCount = 0;
		g->nrtbEnabled = true;
		return true;
	}
	catch (const std::exception& e) {
		std::cerr << "Failed to load NRTB: " << e.what() << '\n';
		return false;
	}
}

void readNRTBHeader(const char* f){

	std::ifstream file(f, std::ios::binary | std::ios::ate);

	if (!file.is_open()) {
		std::cerr << "File failed to open" << "\n";
		//return false;
	}
	size_t nrtbSize = file.tellg();
	std::cout << (int)(nrtbSize) << "\n";
	file.seekg(0);
	char headerName[5] = {};
	file.read(headerName, 4);
	std::cout << headerName << "\n";
	uint32_t formatVersion = 0;
	file.read(reinterpret_cast<char*>(&formatVersion), 4);
	std::cout << (int)formatVersion << "\n";
	uint32_t targetSystem = 0;
	file.read(reinterpret_cast<char*>(&targetSystem), 4);
	std::cout << (int)targetSystem << "\n";
	file.close();
}

uint8_t ioRead8(uint32_t address, GBA* g){
	uint32_t off = address - 0x04000000;
	
	switch (off)
	{
		/* =============================== */
		/*           DISPLAY               */
		/* =============================== */

	case 0x000: // DISPCNT
		// write/read dispcnt
		return g->ppu->dispcnt.data & 0xFF;
		
	case 0x001:
		return (g->ppu->dispcnt.data >>8) & 0xFF;


	case 0x004: // DISPSTAT
		return g->ppu->dispstat.data & 0xFF;
	case 0x005: // DISPSTAT
		return (g->ppu->dispstat.data>>8) & 0xFF;
		

	case 0x006: // VCOUNT
		return (g->ppu->VCOUNT) & 0xFF;
	case 0x007:
		return (g->ppu->VCOUNT >> 8) & 0xFF;

		/* BG CONTROL */
	case 0x008: // BG0CNT
		return (g->ppu->bg[0].bgxcnt.data) & 0xFF;
	case 0x009:
		return (g->ppu->bg[0].bgxcnt.data >> 8) & 0xFF;
	case 0x00A: // BG1CNT
		return (g->ppu->bg[1].bgxcnt.data) & 0xFF;
	case 0x00B:
		return (g->ppu->bg[1].bgxcnt.data >> 8) & 0xFF;
	case 0x00C: // BG2CNT
		return (g->ppu->bg[2].bgxcnt.data) & 0xFF;
	case 0x00D:
		return (g->ppu->bg[2].bgxcnt.data >> 8) & 0xFF;
	case 0x00E: // BG3CNT
		return (g->ppu->bg[3].bgxcnt.data) & 0xFF;
	case 0x00F:
		return (g->ppu->bg[3].bgxcnt.data >> 8) & 0xFF;
		

	case 0x048:return (g->ppu->WININ)    & 0xFF;
	case 0x049:return (g->ppu->WININ>>8) & 0xFF;
	case 0x04A:return (g->ppu->WINOUT) 	 & 0xFF;
	case 0x04B:return (g->ppu->WINOUT>>8)& 0xFF;  

	

		/* BLENDING */
	case 0x050: // BLDCNT
		return (g->ppu->BLDCNT) & 0xFF;
	case 0x051:
		return (g->ppu->BLDCNT >> 8) & 0xFF;
	case 0x052: // BLDALPHA
		return (g->ppu->BLDALPHA) & 0xFF;
	case 0x053:
		return (g->ppu->BLDALPHA >> 8) & 0xFF;
	case 0x054: // BLDY
		return (g->ppu->BLDY) & 0xFF;
	case 0x055:
		return (g->ppu->BLDY>> 8) & 0xFF;

		/* =============================== */
		/*            SOUND                */
		/* =============================== */

	case 0x060: // SOUND1CNT_L
	case 0x062: // SOUND1CNT_H
	case 0x064: // SOUND1CNT_X
	case 0x068: // SOUND2CNT_L
	case 0x06C: // SOUND2CNT_H
	case 0x070: // SOUND3CNT_L
	case 0x072: // SOUND3CNT_H
	case 0x074: // SOUND3CNT_X
	case 0x078: // SOUND4CNT_L
	case 0x07C: // SOUND4CNT_H
	case 0x080: // SOUNDCNT_L
	case 0x082: // SOUNDCNT_H
	case 0x084: // SOUNDCNT_X
	case 0x088: // SOUNDBIAS
		break;

		/* FIFOs */
	case 0x0A0: // FIFO A (lower 16)
	case 0x0A2: // FIFO A (upper 16)
	case 0x0A4: // FIFO B (lower 16)
	case 0x0A6: // FIFO B (upper 16)
		break;

		/* =============================== */
		/*          DMA CHANNELS           */
		/* =============================== */

	
	case 0x0BA:return (g->dma[0].control) & 0xFF; // DMA0CNT_H
	case 0x0BB:return (g->dma[0].control >> 8) & 0xFF;

	
	case 0x0C6:return (g->dma[1].control) & 0xFF;
	case 0x0C7:return (g->dma[1].control >> 8) & 0xFF;

	
	case 0x0D2:return (g->dma[2].control) & 0xFF;
	case 0x0D3:return (g->dma[2].control >> 8) & 0xFF;

	case 0x0DE:return (g->dma[3].control) & 0xFF;
	case 0x0DF:return (g->dma[3].control >> 8) & 0xFF;

		/* =============================== */
		/*            TIMERS               */
		/* =============================== */

	case 0x100:return (g->timer[0].reload) & 0xFF; // TM0CNT_L
	case 0x101:return (g->timer[0].reload >> 8) & 0xFF;
	case 0x102:return (g->timer[0].control) & 0xFF; // T // TM0CNT_H
	case 0x103:return (g->timer[0].control >> 8) & 0xFF;
	case 0x104:return (g->timer[1].reload) & 0xFF; // TM // TM1CNT_L
	case 0x105:return (g->timer[1].reload >> 8) & 0xFF;
	case 0x106:return (g->timer[1].control) & 0xFF; // T // TM1CNT_H
	case 0x107:return (g->timer[1].control >> 8) & 0xFF;
	case 0x108:return (g->timer[2].reload) & 0xFF; // TM
	case 0x109:return (g->timer[2].reload >> 8) & 0xFF;
	case 0x10A:return (g->timer[2].control) & 0xFF; // T
	case 0x10B:return (g->timer[2].control >> 8) & 0xFF;
	case 0x10C:return (g->timer[3].reload) & 0xFF; // TM
	case 0x10D:return (g->timer[3].reload >> 8) & 0xFF;
	case 0x10E:return (g->timer[3].control) & 0xFF; // T
	case 0x10F:return (g->timer[3].control >> 8) & 0xFF;

		/* =============================== */
		/*    SERIAL / COMMUNICATION       */
		/* =============================== */

	case 0x120: // SIODATA32_L
	case 0x122:
	case 0x124: // SIOMULTI0
	case 0x128: // SIOCNT
		break;

		/* =============================== */
		/*              KEY INPUT          */
		/* =============================== */

	case 0x130: // KEYINPUT (read-only)
	case 0x132: // KEYCNT
		break;

		/* =============================== */
		/*        INTERRUPT CONTROL        */
		/* =============================== */

	case 0x200: // IE
		return (g->bus->ioR.IE) & 0xFF;
	case 0x201:
		return (g->bus->ioR.IE>>8) & 0xFF;
		

	case 0x202: // IF
		return (g->bus->ioR.IF) & 0xFF;
	case 0x203:
		return (g->bus->ioR.IE>>8) & 0xFF;

	case 0x204: // WAITCNT
		return (g->bus->ioR.WAITCNT) & 0xFF;
	case 0x205:
		return (g->bus->ioR.WAITCNT>>8) & 0xFF;

	case 0x208: // IME
		return (g->bus->ioR.IME) & 0xFF;
	case 0x209:
		return (g->bus->ioR.IME>>8) & 0xFF;

		/* =============================== */
		/*          SYSTEM CONTROL         */
		/* =============================== */

	case 0x300: // POSTFLG
		return (g->bus->ioR.POSTFLG);
	case 0x301: // HALTCNT
		break;

		/* =============================== */
		/*          DEFAULT FALLBACK       */
		/* =============================== */

	default:
		// unknown / unused IO addresses
		
		break;
	}

	return 0;
}

uint16_t ioRead16(uint32_t address, GBA* g){
	

	uint8_t firstBit = ioRead8(address, g);
	uint8_t secondBit = ioRead8(address + 1, g);
	return (secondBit << 8) | firstBit;

	
}

uint32_t ioRead32(uint32_t address, GBA* g){
	

	uint8_t firstBit = ioRead8(address, g);
	uint8_t secondBit = ioRead8(address + 1, g);
	uint8_t thirdBit = ioRead8(address + 2, g);
	uint8_t fourthBit = ioRead8(address + 3, g);
	return (fourthBit <<24)|(thirdBit << 16) | (secondBit << 8) | firstBit;
	
}

void ioWrite8(uint32_t address, uint8_t data, GBA* g){
	uint32_t off = address - 0x04000000;

	switch (off)
	{
		/* =============================== */
		/*           DISPLAY               */
		/* =============================== */

	case 0x000: // DISPCNT
		// write/read dispcnt
		g->ppu->dispcnt.data = (g->ppu->dispcnt.data & 0xFF00) | data;
		g->ppu->dispcnt.bgMode = data & 7;
		g->ppu->dispcnt.framSelect = (data>>4) & 1;
		g->ppu->dispcnt.hblankInterval = (data>>5) & 1;
		g->ppu->dispcnt.obj_Vram_Mapping = (data>>6) & 1;
		g->ppu->dispcnt.forcedBlank = (data>>7) & 1;
		break;
	case 0x001: // DISPCNT
		// write/read dispcnt
		g->ppu->dispcnt.data = (g->ppu->dispcnt.data & 0xFF) | (data<<8);
		g->ppu->dispcnt.BG0 = data & 1;
		g->ppu->dispcnt.BG1 = (data>>1) & 1;
		g->ppu->dispcnt.BG2 = (data>>2) & 1;
		g->ppu->dispcnt.BG3 = (data>>3) & 1;
		g->ppu->dispcnt.OBJ = (data>>4) & 1;
		g->ppu->dispcnt.window0 = (data>>5) & 1;
		g->ppu->dispcnt.window1 = (data>>6) & 1;
		g->ppu->dispcnt.obj_win_display_flag = (data>>7) & 1;
		break;

	case 0x004: // DISPSTAT
		g->ppu->dispstat.data = (g->ppu->dispstat.data & 0xFF00) | data;
		g->ppu->dispstat.vblankIRQ = (data >> 3) & 1;
		g->ppu->dispstat.hblankIRQ = (data >> 4) & 1;
		g->ppu->dispstat.vCounterIRQ = (data >> 5) & 1;
		break;
	case 0x005: // DISPSTAT
		g->ppu->dispstat.data = (g->ppu->dispstat.data & 0xFF) | (data<<8);
		g->ppu->dispstat.vCountSetting = data;
		break;



		/* BG CONTROL */
	case 0x008: // BG0CNT
		g->ppu->bg[0].bgxcnt.data = (g->ppu->bg[0].bgxcnt.data & 0xFF00) | data;
		g->ppu->bg[0].bgxcnt.bgPriority = data & 3;
		g->ppu->bg[0].bgxcnt.charBaseBlock = (data >> 2) & 3;
		g->ppu->bg[0].bgxcnt.mosiac = (data >> 6) & 1;
		g->ppu->bg[0].bgxcnt.colorPalette = (data >> 7) & 1;
		g->ppu->bgPriority[g->ppu->bg[0].bgxcnt.bgPriority] = bg0;
		break;
	case 0x009: // BG0CNT
		g->ppu->bg[0].bgxcnt.data = (g->ppu->bg[0].bgxcnt.data  & 0xFF) | (data<<8);
		g->ppu->bg[0].bgxcnt.screenBaseBlock = data& 0x1F;
		g->ppu->bg[0].bgxcnt.bg2Bg3 = (data >> 5) & 1;
		g->ppu->bg[0].bgxcnt.screenSize = (data >> 6) & 3;
		break;
	case 0x00A: // BG1CNT
		g->ppu->bg[1].bgxcnt.data = (g->ppu->bg[1].bgxcnt.data & 0xFF00) | data;
		g->ppu->bg[1].bgxcnt.bgPriority = data & 3;
		g->ppu->bg[1].bgxcnt.charBaseBlock = (data >> 2) & 3;
		g->ppu->bg[1].bgxcnt.mosiac = (data >> 6) & 1;
		g->ppu->bg[1].bgxcnt.colorPalette = (data >> 7) & 1;
		g->ppu->bgPriority[g->ppu->bg[1].bgxcnt.bgPriority] = bg1;
		break;
	case 0x00B:
		g->ppu->bg[1].bgxcnt.data = (g->ppu->bg[1].bgxcnt.data & 0xFF) | (data << 8);
		g->ppu->bg[1].bgxcnt.screenBaseBlock = data & 0x1F;
		g->ppu->bg[1].bgxcnt.bg2Bg3 = (data >> 5) & 1;
		g->ppu->bg[1].bgxcnt.screenSize = (data >> 6) & 3;
		break;
	case 0x00C: // BG2CNT
		g->ppu->bg[2].bgxcnt.data = (g->ppu->bg[2].bgxcnt.data & 0xFF00) | data;
		g->ppu->bg[2].bgxcnt.bgPriority = data & 3;
		g->ppu->bg[2].bgxcnt.charBaseBlock = (data >> 2) & 3;
		g->ppu->bg[2].bgxcnt.mosiac = (data >> 6) & 1;
		g->ppu->bg[2].bgxcnt.colorPalette = (data >> 7) & 1;
		g->ppu->bgPriority[g->ppu->bg[2].bgxcnt.bgPriority] = bg2;
		break;
	case 0x00D:
		g->ppu->bg[2].bgxcnt.data = (g->ppu->bg[2].bgxcnt.data & 0xFF) | (data << 8);
		g->ppu->bg[2].bgxcnt.screenBaseBlock = data & 0x1F;
		g->ppu->bg[2].bgxcnt.bg2Bg3 = (data >> 5) & 1;
		g->ppu->bg[2].bgxcnt.screenSize = (data >> 6) & 3;
		break;
	case 0x00E: // BG3CNT
		g->ppu->bg[3].bgxcnt.data = (g->ppu->bg[3].bgxcnt.data & 0xFF00) | data;
		g->ppu->bg[3].bgxcnt.bgPriority = data & 3;
		g->ppu->bg[3].bgxcnt.charBaseBlock = (data >> 2) & 3;
		g->ppu->bg[3].bgxcnt.mosiac = (data >> 6) & 1;
		g->ppu->bg[3].bgxcnt.colorPalette = (data >> 7) & 1;
		g->ppu->bgPriority[g->ppu->bg[3].bgxcnt.bgPriority] = bg3;
		break;
	case 0x00F:
		g->ppu->bg[3].bgxcnt.data = (g->ppu->bg[3].bgxcnt.data & 0xFF) | (data << 8);
		g->ppu->bg[3].bgxcnt.screenBaseBlock = data & 0x1F;
		g->ppu->bg[3].bgxcnt.bg2Bg3 = (data >> 5) & 1;
		g->ppu->bg[3].bgxcnt.screenSize = (data >> 6) & 3;
		break;

		/* BG OFFSETS */
	case 0x010: case 0x011: case 0x012: case 0x013:
    case 0x014: case 0x015: case 0x016: case 0x017:
    case 0x018: case 0x019: case 0x01A: case 0x01B:
    case 0x01C: case 0x01D: case 0x01E: case 0x01F: {
        auto& scroll = g->ppu->bg[(off - 0x10) / 4].bgscroll;
        auto& value = (off & 2) ? scroll.y : scroll.x;
        value = (off & 1) ? (value & 255) | ((data & 1) << 8)
                          : (value & 256) | data;
        break;
    }

    /* BG AFFINE */
	case 0x020:g->ppu->BG2PA = (g->ppu->BG2PA & 0xFF00) | data; break; // BG2PA
	case 0x021:g->ppu->BG2PA = (g->ppu->BG2PA & 0xFF) | (data << 8); break;
	case 0x022:g->ppu->BG2PB = (g->ppu->BG2PB & 0xFF00) | data; break; // BG2PB
	case 0x023:g->ppu->BG2PB = (g->ppu->BG2PB & 0xFF) | (data<<8); break;
	case 0x024:g->ppu->BG2PC = (g->ppu->BG2PC & 0xFF00) | data; break; // BG2PC
	case 0x025:g->ppu->BG2PC = (g->ppu->BG2PC & 0xFF) | (data<<8); break;
	case 0x026:g->ppu->BG2PD = (g->ppu->BG2PD & 0xFF00) | data; break; // BG2PD
	case 0x027:g->ppu->BG2PD = (g->ppu->BG2PD & 0xFF) | (data<<8); break;
	case 0x028:g->ppu->BG2X_L = (g->ppu->BG2X_L & 0xFF00) | data; break; // BG2X_L
	case 0x029:g->ppu->BG2X_L = (g->ppu->BG2X_L & 0xFF) | (data << 8); break;
	case 0x02A:g->ppu->BG2X_H = (g->ppu->BG2X_H & 0xFF00) | data; break;// BG2X_H
	case 0x02B:g->ppu->BG2X_H = (g->ppu->BG2X_H & 0xFF) | (data << 8); break;
	case 0x02C:g->ppu->BG2Y_L = (g->ppu->BG2Y_L & 0xFF00) | data; break;  // BG2Y_L
	case 0x02D:g->ppu->BG2Y_L = (g->ppu->BG2Y_L & 0xFF) | (data << 8); break;
	case 0x02E:g->ppu->BG2Y_H = (g->ppu->BG2Y_H & 0xFF00) | data; break; // BG2Y_H
	case 0x02F:g->ppu->BG2Y_H = (g->ppu->BG2Y_H & 0xFF) | (data << 8); break;

	case 0x030:g->ppu->BG3PA = (g->ppu->BG3PA & 0xFF00) | data; break;  // BG3PA
	case 0x031:g->ppu->BG3PA = (g->ppu->BG3PA & 0xFF) | (data << 8); break;
	case 0x032:g->ppu->BG3PB = (g->ppu->BG3PB & 0xFF00) | data; break;  // BG3PB
	case 0x033:g->ppu->BG3PB = (g->ppu->BG3PB & 0xFF) | (data<<8); break;
	case 0x034:g->ppu->BG3PC = (g->ppu->BG3PC & 0xFF00) | data; break; // BG3PC
	case 0x035:g->ppu->BG3PC = (g->ppu->BG3PC & 0xFF) | (data<<8); break;
	case 0x036:g->ppu->BG3PD = (g->ppu->BG3PD & 0xFF00) | data; break;  // BG3PD
	case 0x037:g->ppu->BG3PD = (g->ppu->BG3PD & 0xFF) | (data<<8); break;
	case 0x038:g->ppu->BG3X_L = (g->ppu->BG3X_L & 0xFF00) | data; break;  // BG3X_L
	case 0x039:g->ppu->BG3X_L = (g->ppu->BG3X_L & 0xFF) | (data << 8); break;
	case 0x03A:g->ppu->BG3X_H = (g->ppu->BG3X_H & 0xFF00) | data; break; // BG3X_H
	case 0x03B:g->ppu->BG3X_H = (g->ppu->BG3X_H & 0xFF) | (data << 8); break;
	case 0x03C:g->ppu->BG3Y_L = (g->ppu->BG3Y_L & 0xFF00) | data; break;    // BG3Y_L
	case 0x03D:g->ppu->BG3Y_L = (g->ppu->BG3Y_L & 0xFF) | (data << 8); break;
	case 0x03E:g->ppu->BG3Y_H = (g->ppu->BG3Y_H & 0xFF00) | data; break;  // BG3Y_H
	case 0x03F:g->ppu->BG3Y_H = (g->ppu->BG3Y_H & 0xFF) | (data << 8); break;

		/* WINDOW + MOSAIC */
	case 0x040:g->ppu->win[0].H = (g->ppu->win[0].H & 0xFF00) | data; break; // WIN0H
	case 0x041: g->ppu->win[0].H = (g->ppu->win[0].H & 0xFF) | (data<<8); break;
	case 0x042:g->ppu->win[1].H = (g->ppu->win[1].H & 0xFF00) | data; break; //  // WIN1H
	case 0x043: g->ppu->win[1].H = (g->ppu->win[1].H & 0xFF) | (data<<8); break;
	case 0x044:g->ppu->win[0].V = (g->ppu->win[0].V & 0xFF00) | data; break; //  // WIN0V
	case 0x045: g->ppu->win[0].V = (g->ppu->win[0].V & 0xFF) | (data<<8); break;
	case 0x046:g->ppu->win[1].V = (g->ppu->win[1].V & 0xFF00) | data; break; //  // WIN1V
	case 0x047: g->ppu->win[1].V = (g->ppu->win[1].V & 0xFF) | (data<<8); break;
	case 0x048:g->ppu->WININ = (g->ppu->WININ & 0xFF00) | data; break; // WININ
	case 0x049:g->ppu->WININ = (g->ppu->WININ & 0xFF) | (data << 8); break;
	case 0x04A:g->ppu->WINOUT = (g->ppu->WINOUT & 0xFF00) | data; break; // W // WINOUT
	case 0x04B:g->ppu->WINOUT = (g->ppu->WINOUT & 0xFF) | (data << 8); break;
	case 0x04C:g->ppu->MOSAIC = (g->ppu->MOSAIC & 0xFF00) | data; break; // W // MOSAIC
	case 0x04D:g->ppu->MOSAIC = (g->ppu->MOSAIC & 0xFF) | (data << 8); break;

		/* BLENDING */
	case 0x050:g->ppu->BLDCNT = (g->ppu->BLDCNT & 0xFF00) | data; break; // W // BLDCNT
	case 0x051:g->ppu->BLDCNT = (g->ppu->BLDCNT & 0xFF) | (data << 8); break;
	case 0x052:g->ppu->BLDALPHA = (g->ppu->BLDALPHA & 0xFF00) | data; break; // W // BLDALPHA
	case 0x053:g->ppu->BLDALPHA = (g->ppu->BLDALPHA & 0xFF) | (data << 8); break;
	case 0x054:g->ppu->BLDY = (g->ppu->BLDY & 0xFF00) | data; break; // W // BLDY
	case 0x055:g->ppu->BLDY = (g->ppu->BLDY & 0xFF) | (data << 8); break;

		/* =============================== */
		/*            SOUND                */
		/* =============================== */

	case 0x060: // SOUND1CNT_L
	case 0x062: // SOUND1CNT_H
	case 0x064: // SOUND1CNT_X
	case 0x068: // SOUND2CNT_L
	case 0x06C: // SOUND2CNT_H
	case 0x070: // SOUND3CNT_L
	case 0x072: // SOUND3CNT_H
	case 0x074: // SOUND3CNT_X
	case 0x078: // SOUND4CNT_L
	case 0x07C: // SOUND4CNT_H
	case 0x080: // SOUNDCNT_L
	case 0x082: // SOUNDCNT_H
	case 0x084: // SOUNDCNT_X
	case 0x088: // SOUNDBIAS
		break;

		/* FIFOs */
	case 0x0A0: // FIFO A (lower 16)
	case 0x0A2: // FIFO A (upper 16)
	case 0x0A4: // FIFO B (lower 16)
	case 0x0A6: // FIFO B (upper 16)
		break;

		/* =============================== */
		/*          DMA CHANNELS           */
		/* =============================== */

	case 0x0B0:g->dma[0].srcAddress = (g->dma[0].srcAddress & 0xFFFF00) | data;break;
	case 0x0B1:g->dma[0].srcAddress = (g->dma[0].srcAddress & 0xFF00FF) | (data << 8); break;
	case 0x0B2:g->dma[0].srcAddress = (g->dma[0].srcAddress & 0xFFFF) | (data << 16); break;
	case 0x0B3:g->dma[0].srcAddress = (g->dma[0].srcAddress & 0x00FFFFFF) | (data << 24); break;
	case 0x0B4:g->dma[0].destAddress = (g->dma[0].destAddress & 0xFFFF00) | data; break;
	case 0x0B5:g->dma[0].destAddress = (g->dma[0].destAddress & 0xFF00FF) | (data << 8); break;
	case 0x0B6:g->dma[0].destAddress = (g->dma[0].destAddress & 0xFFFF) | (data << 16); break;
	case 0x0B7:g->dma[0].destAddress = (g->dma[0].destAddress & 0x00FFFFFF) | (data << 24); break;
	case 0x0B8:g->dma[0].wordCount = (g->dma[0].wordCount & 0xFF00) | data; break;
	case 0x0B9:g->dma[0].wordCount = (g->dma[0].wordCount & 0xFF) | (data << 8); break;
	case 0x0BA:dma_control_write(g, data, 1, 0); break;
	case 0x0BB:dma_control_write(g, data, 2, 0); break;

	case 0x0BC:g->dma[1].srcAddress = (g->dma[1].srcAddress & 0xFFFF00) | data; break;
	case 0x0BD:g->dma[1].srcAddress = (g->dma[1].srcAddress & 0xFF00FF) | (data << 8); break;
	case 0x0BE:g->dma[1].srcAddress = (g->dma[1].srcAddress & 0xFFFF) | (data << 16); break;
	case 0x0BF:g->dma[1].srcAddress = (g->dma[1].srcAddress & 0x00FFFFFF) | (data << 24); break;
	case 0x0C0:g->dma[1].destAddress = (g->dma[1].destAddress & 0xFFFF00) | data; break;
	case 0x0C1:g->dma[1].destAddress = (g->dma[1].destAddress & 0xFF00FF) | (data << 8); break;
	case 0x0C2:g->dma[1].destAddress = (g->dma[1].destAddress & 0xFFFF) | (data << 16); break;
	case 0x0C3:g->dma[1].destAddress = (g->dma[1].destAddress & 0x00FFFFFF) | (data << 24); break;
	case 0x0C4:g->dma[1].wordCount = (g->dma[1].wordCount & 0xFF00) | data; break;
	case 0x0C5:g->dma[1].wordCount = (g->dma[1].wordCount & 0xFF) | (data << 8); break;
	case 0x0C6:dma_control_write(g, data, 1, 1); break;
	case 0x0C7:dma_control_write(g, data, 2, 1); break;

	case 0x0C8:g->dma[2].srcAddress = (g->dma[2].srcAddress & 0xFFFF00) | data; break;
	case 0x0C9:g->dma[2].srcAddress = (g->dma[2].srcAddress & 0xFF00FF) | (data << 8); break;
	case 0x0CA:g->dma[2].srcAddress = (g->dma[2].srcAddress & 0xFFFF) | (data << 16); break;
	case 0x0CB:g->dma[2].srcAddress = (g->dma[2].srcAddress & 0x00FFFFFF) | (data << 24); break;
	case 0x0CC:g->dma[2].destAddress = (g->dma[2].destAddress & 0xFFFF00) | data; break;
	case 0x0CD:g->dma[2].destAddress = (g->dma[2].destAddress & 0xFF00FF) | (data << 8); break;
	case 0x0CE:g->dma[2].destAddress = (g->dma[2].destAddress & 0xFFFF) | (data << 16); break;
	case 0x0CF:g->dma[2].destAddress = (g->dma[2].destAddress & 0x00FFFFFF) | (data << 24); break;
	case 0x0D0:g->dma[2].wordCount = (g->dma[2].wordCount & 0xFF00) | data; break;
	case 0x0D1:g->dma[2].wordCount = (g->dma[2].wordCount & 0xFF) | (data << 8); break;
	case 0x0D2:dma_control_write(g, data, 1, 2); break;
	case 0x0D3:dma_control_write(g, data, 2, 2); break;

	case 0x0D4:g->dma[3].srcAddress = (g->dma[3].srcAddress & 0xFFFF00) | data;break;
	case 0x0D5:g->dma[3].srcAddress = (g->dma[3].srcAddress & 0xFF00FF) | (data<<8);break;
	case 0x0D6:g->dma[3].srcAddress = (g->dma[3].srcAddress & 0xFFFF) | (data<<16);break;
	case 0x0D7:g->dma[3].srcAddress = (g->dma[3].srcAddress & 0x00FFFFFF) | (data << 24);break;
	case 0x0D8:g->dma[3].destAddress = (g->dma[3].destAddress & 0xFFFF00) | data; break;
	case 0x0D9:g->dma[3].destAddress = (g->dma[3].destAddress & 0xFF00FF) | (data << 8); break;
	case 0x0DA:g->dma[3].destAddress = (g->dma[3].destAddress & 0xFFFF) | (data << 16); break;
	case 0x0DB:g->dma[3].destAddress = (g->dma[3].destAddress & 0x00FFFFFF) | (data << 24);break;
	case 0x0DC:g->dma[3].wordCount = (g->dma[3].wordCount & 0xFF00) | data;break;
	case 0x0DD:g->dma[3].wordCount = (g->dma[3].wordCount & 0xFF) | (data<<8);break;
	case 0x0DE:dma_control_write(g, data, 1, 3); break;
	case 0x0Df:dma_control_write(g, data, 2, 3); break;


		/* =============================== */
		/*            TIMERS               */
		/* =============================== */

	case 0x100: // TM0CNT_L
		g->timer[0].reload = (g->timer[0].reload & 0xFF00) | data; return;
	case 0x101:
		g->timer[0].reload = (g->timer[0].reload & 0xFF) | (data << 8); break;
	case 0x102: // TM0CNT_H
		updateTimerVariable(0, data, g); return;
	case 0x103:g->timer[0].control = (g->timer[0].control & 0xFF) | (data << 8); break;
	case 0x104: // TM1CNT_L
		g->timer[1].reload = (g->timer[1].reload & 0xFF00) | data; return;
	case 0x105:
		g->timer[1].reload = (g->timer[1].reload & 0xFF) | (data << 8); break;
	case 0x106: // TM1CNT_H
		updateTimerVariable(1, data, g); return;
	case 0x107:g->timer[1].control = (g->timer[1].control & 0xFF) | (data << 8); break;
	case 0x108:
		g->timer[2].reload = (g->timer[2].reload & 0xFF00) | data; return;
	case 0x109:
		g->timer[2].reload = (g->timer[2].reload & 0xFF) | (data << 8); break;
	case 0x10A:
		updateTimerVariable(2, data, g); return;
	case 0x10B:g->timer[2].control = (g->timer[2].control & 0xFF) | (data << 8); break;
	case 0x10C:g->timer[3].reload = (g->timer[3].reload & 0xFF00) | data; return;
	case 0x10D:g->timer[3].reload = (g->timer[3].reload & 0xFF) | (data << 8); break;
	case 0x10E:
		updateTimerVariable(3, data, g); 
		break;
	case 0x10F:g->timer[3].control = (g->timer[3].control & 0xFF) | (data << 8); break;

		/* =============================== */
		/*    SERIAL / COMMUNICATION       */
		/* =============================== */

	case 0x120: // SIODATA32_L
	case 0x122:
	case 0x124: // SIOMULTI0
	case 0x128: // SIOCNT
		break;

		/* =============================== */
		/*              KEY INPUT          */
		/* =============================== */

	case 0x130: // KEYINPUT (read-only)
	case 0x132: // KEYCNT
		break;

		/* =============================== */
		/*        INTERRUPT CONTROL        */
		/* =============================== */

	case 0x200: // IE
		g->bus->ioR.IE = (g->bus->ioR.IE & 0xFF00) | data;
		break;
	case 0x201:
		g->bus->ioR.IE = (g->bus->ioR.IE & 0xFF) | (data<<8);
		break;

	case 0x202: // IF
		g->bus->ioR.IF = (g->bus->ioR.IF & 0xFF00) | data;
		break;
	case 0x203:
		g->bus->ioR.IF = (g->bus->ioR.IF & 0xFF) | (data<<8);
		break;

	case 0x204: // WAITCNT
		g->bus->ioR.WAITCNT = (g->bus->ioR.WAITCNT & 0xFF00) | data;
		setWState(g);
		break;
	case 0x205:
		g->bus->ioR.WAITCNT = (g->bus->ioR.WAITCNT & 0xFF) | (data<<8);
		setWState(g);
		break;

	case 0x208: // IME
		g->bus->ioR.IME = (g->bus->ioR.IME & 0xFF00) | data;
		break;
	case 0x209:
		g->bus->ioR.IME = (g->bus->ioR.IME & 0xFF) | (data<<8);
		break;

		/* =============================== */
		/*          SYSTEM CONTROL         */
		/* =============================== */

	case 0x300: // POSTFLG
		g->bus->ioR.POSTFLG = data;
		break;
	case 0x301: // HALTCNT
		break;

		/* =============================== */
		/*          DEFAULT FALLBACK       */
		/* =============================== */

	default:
		// unknown / unused IO addresses
		break;
	}

	
}

void ioWrite16(uint32_t address, uint16_t data, GBA* g){
	
	ioWrite8(address, data & 0xFF, g);
	ioWrite8(address+1, data >>8, g);

	

	
}

void ioWrite32(uint32_t address, uint32_t data, GBA* g){
	
	ioWrite8(address, data & 0xFF, g);
	ioWrite8(address + 1, data >>8, g);
	ioWrite8(address + 2, data >> 16, g);
	ioWrite8(address + 3, data >> 24, g);
	

	
}

void setWState(GBA* g){
	const uint8_t waitVals[4] = { 4,3,2,8 };
	g->bus->waitSValues.sram = waitVals[(g->bus->ioR.WAITCNT) & 3];
	g->bus->waitSValues.ws0_n = waitVals[(g->bus->ioR.WAITCNT>>2) & 3];
	if ((g->bus->ioR.WAITCNT >> 4) & 1) {
		g->bus->waitSValues.ws0_s= 1;
	}
	else {
		g->bus->waitSValues.ws0_s=2;
	}
	g->bus->waitSValues.ws1_n = waitVals[(g->bus->ioR.WAITCNT >> 5) & 3];
	if ((g->bus->ioR.WAITCNT >> 7) & 1) {
		g->bus->waitSValues.ws1_s = 1;
	}
	else {
		g->bus->waitSValues.ws1_s = 4;
	}
	g->bus->waitSValues.ws2_n = waitVals[(g->bus->ioR.WAITCNT >> 8) & 3];
	if ((g->bus->ioR.WAITCNT >> 10) & 1) {
		g->bus->waitSValues.ws2_s = 1;
	}
	else {
		g->bus->waitSValues.ws2_s = 8;
	}
	g->bus->waitSValues.prefetch = (g->bus->ioR.WAITCNT >> 14) & 1;
	
}

uint8_t waitValueReturn(GBA* g, bool isSequential, int waitState){
	switch (waitState){
	case 0: {
		if (isSequential) {
			return g->bus->waitSValues.ws0_s;
		}
		return g->bus->waitSValues.ws0_n;
		
	}
	case 1: {
		if (isSequential) {
			return g->bus->waitSValues.ws1_s;
		}
		return g->bus->waitSValues.ws1_n;
	}
	case 2: {
		if (isSequential) {
			return g->bus->waitSValues.ws2_s;
		}
		return g->bus->waitSValues.ws2_n;
	}
	default:
		break;
	}
	return 0;
}
