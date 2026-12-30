#include "ARM7TDMI.h"
#include <fstream>
#include <iostream>
#include <cstdlib> // For rand() and srand()
#include <ctime>
#include "HDA.h"
#include "Bus.h"


const uint16_t opcodeMaskes[7] = { 0xFF00 , 0xF800, 0xF000,0xF600,0xE000,0xF200,0xFC00 };
//Forward declaration
void loadCPSR(uint32_t value, GBA* g);
uint32_t packCPSR(GBA* g);
uint32_t readSPSR(uint8_t r, GBA* g);
void writeSPSR(uint32_t data, uint8_t r, GBA* g);
void pipelineTick(GBA* g);
void enterIRQ(GBA* g);
bool loadBios(GBA* g);
int calcM(uint32_t rs, bool signedMul);

bool conditionField(uint32_t b, GBA* g);
void cycle(GBA* g);
bool runComparaison(uint8_t S, uint8_t D, uint8_t n, uint8_t s, uint8_t m);
void updateMode(GBA* g);
void updateModeCpsr(uint8_t m4, uint8_t m3, uint8_t m2, uint8_t m1, uint8_t m0, GBA* g);
bool isMultiply(uint32_t o);
bool isBBL(uint32_t o);
void bbl(uint32_t o, GBA* g);
bool isBBE(uint32_t o);
void bbe(uint32_t o, GBA* g);
bool isBlockTransfer(uint32_t o);
void blockTransfer(uint32_t o, GBA* g);
void swe(uint32_t o, GBA* g);
bool isUndifed(uint32_t o);
void undefied(uint32_t o);
bool isSingleDTransfer(uint32_t o);
void singleDTransfer(uint32_t o, GBA* g);
void armALU(uint32_t o, GBA* g);
void pcrTransfer(uint32_t o, GBA* g);
void halfTransfer(uint32_t instr, GBA* g);
void SWP(uint32_t instr, GBA* g);
uint32_t ror(uint32_t shift, uint32_t amount);
void msr(uint16_t t, GBA* g);
void addSub(uint16_t t, GBA* g);
void mcasi(uint16_t t, GBA* g);
void alu(uint16_t t, GBA* g);
void hrbe(uint16_t t, GBA* g);
void lpc(uint16_t t, GBA* g);
void lsro(uint16_t t, GBA* g);
void lshalfword(uint16_t t, GBA* g);
void lsio(uint16_t t, GBA* g);
void lsh(uint16_t t, GBA* g);
void ldsp(uint16_t t, GBA* g);
void gda(uint16_t t, GBA* g);
void aosp(uint16_t t, GBA* g);
void ppr(uint16_t t, GBA* g);
void mls(uint16_t t, GBA* g);
void cBranch(uint16_t t, GBA* g);
void unCBranch(uint16_t t, GBA* g);
void longBranchL(uint16_t t, GBA* g);
void writeRegister8(uint8_t r, uint8_t data, GBA* g);
void writeRegister16(uint8_t r, uint16_t data, GBA* g);
void writeRegister32(uint8_t r, uint32_t data, GBA* g);
uint8_t readRegister8(uint8_t r, GBA* g);
uint16_t readRegister16(uint8_t r, GBA* g);
uint32_t readRegister32(uint8_t r, GBA* g);
void sib(uint16_t t, GBA* g);
void Multiply(uint32_t o, GBA* g);
void MUL(uint8_t S, uint8_t D, uint8_t n, uint8_t s, uint8_t m, GBA* g);
void MLA(uint8_t S, uint8_t D, uint8_t n, uint8_t s, uint8_t m, GBA* g);
uint8_t read8(uint32_t address, GBA* g);
uint16_t read16(uint32_t address, GBA* g);
uint32_t read32(uint32_t address, GBA* g);
void write8(uint32_t address, uint8_t data, GBA* g);
void write16(uint32_t address, uint16_t data, GBA* g);
void write32(uint32_t address, uint32_t data, GBA* g);

void writePC(GBA* g, uint32_t data);







void ARM7TDMI::loadRegisters(uint32_t r, int index){
	cpuRegisters.Register[index] = r;
}
void ARM7TDMI::loadFIQ(uint32_t f, int index){
	cpuRegisters.RFIQ[index] = f;
}
void ARM7TDMI::loadSVC(uint32_t s, int index){
	cpuRegisters.RSVC[index] = s;
}
void ARM7TDMI::loadABT(uint32_t s, int index){
	cpuRegisters.RABT[index] = s;
}
void ARM7TDMI::loadIRQ(uint32_t s, int index){
	cpuRegisters.RIRQ[index] = s;
}
void ARM7TDMI::loadUND(uint32_t s, int index){
	cpuRegisters.RUND[index] = s;
}
void ARM7TDMI::loadSPSR(uint32_t s, int index){
	cpuRegisters.SPSR[index] = s;
}
void ARM7TDMI::loadPipe(uint32_t s, int index){
	Instructions i; 
	i.size.armCode = s;
	pipe.data[index] = i;
	pipe.size++;
}
void loadCPSR(uint32_t value,GBA* g){
    g->arm->cpsr.N = (value >> 31) & 1;
    g->arm->cpsr.Z = (value >> 30) & 1;
    g->arm->cpsr.C = (value >> 29) & 1;
    g->arm->cpsr.V = (value >> 28) & 1;
    g->arm->cpsr.Q = (value >> 27) & 1;
    g->arm->cpsr.bit26 = (value >> 26) & 1;
    g->arm->cpsr.bit25 = (value >> 25) & 1;
    g->arm->cpsr.J = (value >> 24) & 1;
    g->arm->cpsr.bit23 = (value >> 23) & 1;
    g->arm->cpsr.bit22 = (value >> 22) & 1;
    g->arm->cpsr.bit21 = (value >> 21) & 1;
    g->arm->cpsr.bit20 = (value >> 20) & 1;
    g->arm->cpsr.bit19 = (value >> 19) & 1;
    g->arm->cpsr.bit18 = (value >> 18) & 1;
    g->arm->cpsr.bit17 = (value >> 17) & 1;
    g->arm->cpsr.bit16 = (value >> 16) & 1;
    g->arm->cpsr.bit15 = (value >> 15) & 1;
    g->arm->cpsr.bit14 = (value >> 14) & 1;
    g->arm->cpsr.bit13 = (value >> 13) & 1;
    g->arm->cpsr.bit12 = (value >> 12) & 1;
    g->arm->cpsr.bit11 = (value >> 11) & 1;
    g->arm->cpsr.bit10 = (value >> 10) & 1;
    g->arm->cpsr.E = (value >> 9) & 1;
    g->arm->cpsr.A = (value >> 8) & 1;
    g->arm->cpsr.I = (value >> 7) & 1;
    g->arm->cpsr.F = (value >> 6) & 1;
    g->arm->cpsr.T = (value >> 5) & 1;
    g->arm->cpsr.mode4 = (value >> 4) & 1;
    g->arm->cpsr.mode3 = (value >> 3) & 1;
    g->arm->cpsr.mode2 = (value >> 2) & 1;
    g->arm->cpsr.mode1 = (value >> 1) & 1;
    g->arm->cpsr.mode0 = (value >> 0) & 1;
    updateMode(g); 

}

uint32_t packCPSR(GBA *g){
    uint32_t psr = 0;
    psr |= (g->arm->cpsr.N & 1) << 31;
    psr |= (g->arm->cpsr.Z & 1) << 30;
    psr |= (g->arm->cpsr.C & 1) << 29;
    psr |= (g->arm->cpsr.V & 1) << 28;
    psr |= (g->arm->cpsr.Q & 1) << 27;
    psr |= (g->arm->cpsr.bit26 & 1) << 26;
    psr |= (g->arm->cpsr.bit25 & 1) << 25;
    psr |= (g->arm->cpsr.J & 1) << 24;
    psr |= (g->arm->cpsr.bit23 & 1) << 23;
    psr |= (g->arm->cpsr.bit22 & 1) << 22;
    psr |= (g->arm->cpsr.bit21 & 1) << 21;
    psr |= (g->arm->cpsr.bit20 & 1) << 20;
    psr |= (g->arm->cpsr.bit19 & 1) << 19;
    psr |= (g->arm->cpsr.bit18 & 1) << 18;
    psr |= (g->arm->cpsr.bit17 & 1) << 17;
    psr |= (g->arm->cpsr.bit16 & 1) << 16;
    psr |= (g->arm->cpsr.bit15 & 1) << 15;
    psr |= (g->arm->cpsr.bit14 & 1) << 14;
    psr |= (g->arm->cpsr.bit13 & 1) << 13;
    psr |= (g->arm->cpsr.bit12 & 1) << 12;
    psr |= (g->arm->cpsr.bit11 & 1) << 11;
    psr |= (g->arm->cpsr.bit10 & 1) << 10;
    psr |= (g->arm->cpsr.E & 1) << 9;
    psr |= (g->arm->cpsr.A & 1) << 8;
    psr |= (g->arm->cpsr.I & 1) << 7;
    psr |= (g->arm->cpsr.F & 1) << 6;
    psr |= (g->arm->cpsr.T & 1) << 5;
    psr |= (g->arm->cpsr.mode4 & 1) << 4;
    psr |= (g->arm->cpsr.mode3 & 1) << 3;
    psr |= (g->arm->cpsr.mode2 & 1) << 2;
    psr |= (g->arm->cpsr.mode1 & 1) << 1;
    psr |= (g->arm->cpsr.mode0 & 1) << 0;
    
    return psr;
    
}

uint32_t ARM7TDMI::readRegister(uint8_t r){
    switch (cpuRegisters.cMode) {
    case SYSTEM: {
        return cpuRegisters.Register[r];

       
    }
    case FIQ: {
        if (r >= 8 && r <= 14) {
            return cpuRegisters.RFIQ[r - 8];
        }
        else {
            return cpuRegisters.Register[r];
        }
       
    }
    case ABORT: {
        if (r >= 13 && r <= 14) {
            return cpuRegisters.RABT[r - 13];
        }
        else {
            return cpuRegisters.Register[r];
        }
       
    }
    case SWI: {
        if (r >= 13 && r <= 14) {
            return cpuRegisters.RSVC[r - 13];
        }
        else {
            return cpuRegisters.Register[r];
        }
    }
    case IRQ: {
        if (r >= 13 && r <= 14) {
            return cpuRegisters.RIRQ[r - 13];
        }
        else {
            return cpuRegisters.Register[r];
        }
    }
    case UNDFIND: {
        if (r >= 13 && r <= 14) {
            return cpuRegisters.RUND[r - 13];
        }
        else {
            return cpuRegisters.Register[r];
        }
    }
    default: {
        return cpuRegisters.Register[r];

    }
    }
    return 0;
}
void ARM7TDMI::writeRegister(uint32_t data, uint8_t r){
    switch (cpuRegisters.cMode) {
    case SYSTEM: {
        cpuRegisters.Register[r] = data;
        break;
    }
    case FIQ: {
        if (r >= 8 && r <= 14) {
            cpuRegisters.RFIQ[r - 8] = data;
            break;
        }
        else {
            cpuRegisters.Register[r] = data;
            break;
        }

    }
    case ABORT: {
        if (r >= 13 && r <= 14) {
            cpuRegisters.RABT[r - 13] = data;
        }
        else {
            cpuRegisters.Register[r] = data;
        }
        break;
    }
    case SWI: {
        if (r >= 13 && r <= 14) {
            cpuRegisters.RSVC[r - 13] = data;
        }
        else {
            cpuRegisters.Register[r] = data;
        }
        break;
    }
    case IRQ: {
        if (r >= 13 && r <= 14) {
            cpuRegisters.RIRQ[r - 13] = data;
        }
        else {
            cpuRegisters.Register[r] = data;
        }

        break;
    }
    case UNDFIND: {
        if (r >= 13 && r <= 14) {
            cpuRegisters.RUND[r - 13] = data;
        }
        else {
            cpuRegisters.Register[r] = data;
        }

        break;
    }
    default: {
        cpuRegisters.Register[r] = data;
        break;
        
    }
    }
}
uint32_t readSPSR(uint8_t r,GBA* g){
    switch (g->arm->cpuRegisters.cMode) {
    case FIQ: {
        return g->arm->cpuRegisters.SPSR[0];
    }
    case SWI: {
        return g->arm->cpuRegisters.SPSR[1];
    }
    case ABORT: {
        return g->arm->cpuRegisters.SPSR[2];
    }
    case IRQ: {
        return g->arm->cpuRegisters.SPSR[3];
    }
    case UNDFIND: {
        return g->arm->cpuRegisters.SPSR[4];
    }
   
    }
    return 0;
}
void writeSPSR(uint32_t data, uint8_t r,GBA* g){
    switch (g->arm->cpuRegisters.cMode) {
    case FIQ: {
        g->arm->cpuRegisters.SPSR[0] = data;
       break;
    }
    case SWI: {
        g->arm->cpuRegisters.SPSR[1] = data;
     break;
    }
    case ABORT: {
        g->arm->cpuRegisters.SPSR[2] = data;
         break;
    }
    case IRQ: {
        g->arm->cpuRegisters.SPSR[3] = data;
        break;
    }
    case UNDFIND: {
        g->arm->cpuRegisters.SPSR[4] = data;
      break;
    }

    }
}
void pipelineTick(GBA* g){
    //Update mode
    if (g->arm->pipe.size > 1) {
        //execute instruction at 0
        Instructions d = g->arm->pipe.data[0];
        Instructions j = g->arm->pipe.data[1];
        g->arm->pipe.data[0] = j;
        g->arm->pipe.size--;
        if (g->arm->cpsr.T) {
            execute16(d.size.thumbCode,g);
           
            if (g->arm->cpuRegisters.Register[PC] == 0x08000000) {
                g->arm->workedJump = true;
            }
            g->arm->instructionCount++;
           
        }
        else {
            if (d.size.armCode == 0xe59f01cc) {
                int sup = 0;
            }
            execute32(d.size.armCode,g);
            if (g->arm->cpuRegisters.Register[PC] == 6441) {
                int hey = 0;
            }
            g->arm->instructionCount++;
           
        }
        if (g->arm->cpuRegisters.Register[PC] == 0x08000000) {
            g->arm->workedJump = true;
        }
    }
   
    Instructions i;
    if (g->arm->cpsr.T) {
        uint16_t data = read16(g->arm->cpuRegisters.Register[PC], g);
        i.size.thumbCode = data;
    }
    else {
        uint32_t data = read32(g->arm->cpuRegisters.Register[PC], g);
        i.size.armCode = data;
    }
    
   
    g->arm->pipe.data[g->arm->pipe.size] = i;
    g->arm->pipe.size++;
    g->arm->cpuRegisters.Register[PC] = (g->arm->cpsr.T) ? g->arm->cpuRegisters.Register[PC] + 2 : g->arm->cpuRegisters.Register[PC] + 4;
    
}

void enterIRQ(GBA* g){
    uint32_t pc = readRegister32(PC, g);
    if (g->arm->cpsr.T) {
        pc -= 2;
    }
    else {
        pc -= 4;
    }
    uint32_t packedCpsr = packCPSR(g);
    updateModeCpsr(1, 0, 0, 1, 0, g);
    writeRegister32(14, pc, g);
    writeSPSR(packedCpsr, 1, g);
    writeRegister8(PC, 0x18, g);
    g->arm->cpsr.I = 1;
    g->arm->cpsr.T = 0;
}

bool loadBios(GBA* g){
    std::ifstream file(HDA_SOURCE_DIR "/Gba_boot.bin", std::ios::binary | std::ios::ate);

    if (!file.is_open()) {
        std::cerr << "File failed to open" << "\n";
        return false;
    }
    size_t romSize = file.tellg();
    file.seekg(0);
    try {
        g->arm->bios = new uint8_t[romSize];
        file.read(reinterpret_cast<char*>(g->arm->bios), romSize);
       
    }
    catch (const std::bad_alloc& e) {
        std::cerr << "File failed to allocate memory" << "\n";
        return false;
    }
    file.close();
    return true;
}



uint8_t decodeArm(uint32_t o){
    if (isMultiply(o))return 0;
    if (isBBL(o))return 1;
    if (isBBE(o))return 2;
    if (isBlockTransfer(o))return 3;
    if ((o & 0xF000000) == 0xF000000)return 4;
    if (isUndifed(o))return 5;
    if (isSingleDTransfer(o))return 6;
    if ((o & 0xF800FF0) == 0x1000090)return 7;
    if ((o & 0xE400F90) == 0x90)return 8;
    if ((o & 0xE400090) == 0x400090)return 8;
    if ((o & 0xFBF0000) == 0x10F0000)return 9;
    if ((o & 0xDB0F000) == 0x120F000)return 9;
    if ((o & 0xC000000) == 0)return 10;

    
    return 0xFF;
}

uint16_t thumbDecoder(uint16_t o){
    if ((o & 0xFF00) == 0xDF00)return 0xDF00;
    if ((o & 0xF800) == 0xE000) return 0xE000;
    if ((o & 0xF000) == 0xD000) return 0xD000;
    if ((o & 0xF000) == 0xC000) return 0xC000;
    if ((o & 0xF000) == 0xF000) return 0xF000;
    if ((o & 0xFF00) == 0xB000) return 0xB000;
    if ((o & 0xF600) == 0xB400) return 0xB400;
    if ((o & 0xF000) == 0x8000) return 0x8000;
    if ((o & 0xF000) == 0x9000) return 0x9000;
    if ((o & 0xF000) == 0xA000) return 0xA000;
    if ((o & 0xE000) == 0x6000) return 0x6000;
    if ((o & 0xF200) == 0x5000) return 0x5000;
    if ((o & 0xF200) == 0x5200) return 0x5200;
    if ((o & 0xF800) == 0x4800) return 0x4800;
    if ((o & 0xFC00) == 0x4400) return 0x4400;
    if ((o & 0xE000) == 0x2000) return 0x2000;
    if ((o & 0xF800) == 0x1800) return 0x1800;
    if ((o & 0xE000) == 0) return 0;
    return 0xFFFF;
}

void printNRTBOutput(ARM7TDMI* a){
    std::cout << "Test executed: " << int(a->cpuRegisters.Register[8]) << std::endl;
    std::cout << "Test passed: " << int(a->cpuRegisters.Register[9]) << std::endl;
    std::cout << "Test failed: " << int(a->cpuRegisters.Register[10]) << std::endl;
    std::cout << "Test failedId: " << int(a->cpuRegisters.Register[11]) << std::endl;
}


bool conditionField(uint32_t b,GBA* g){
    uint8_t cond = (b >> 28) & 0xF; // bits 31–28

    switch (cond) {
    case 0x0: return g->arm->cpsr.Z == 1;                      // EQ
    case 0x1: return g->arm->cpsr.Z == 0;                      // NE
    case 0x2: return g->arm->cpsr.C == 1;                      // CS/HS
    case 0x3: return g->arm->cpsr.C == 0;                      // CC/LO
    case 0x4: return g->arm->cpsr.N == 1;                      // MI
    case 0x5: return g->arm->cpsr.N == 0;                      // PL
    case 0x6: return g->arm->cpsr.V == 1;                      // VS
    case 0x7: return g->arm->cpsr.V == 0;                      // VC
    case 0x8: return (g->arm->cpsr.C && !g->arm->cpsr.Z);              // HI
    case 0x9: return (!g->arm->cpsr.C || g->arm->cpsr.Z);               // LS
    case 0xA: return (g->arm->cpsr.N == g->arm->cpsr.V);               // GE
    case 0xB: return (g->arm->cpsr.N != g->arm->cpsr.V);               // LT
    case 0xC: return (!g->arm->cpsr.Z && (g->arm->cpsr.N == g->arm->cpsr.V));  // GT
    case 0xD: return (g->arm->cpsr.Z || (g->arm->cpsr.N != g->arm->cpsr.V));   // LE
    case 0xE: return true;                             // AL
    case 0xF: return false;                            // NV (usually unused)
    }
    return false;
}
void Multiply(uint32_t o,GBA* g){
    if (!conditionField(o,g))return;
    uint8_t op = (o>>21)& 15;
    
    uint8_t S = (o >> 20) & 1;
    uint8_t Destination = (o >> 16) & 15;
   
    uint8_t n = (o >> 12) & 15;
   
    uint8_t s = (o >> 8) & 15;
    
    uint8_t m = (o & 15);
    
    uint8_t x = (o >> 5) & 1;
    uint8_t y = (o >> 6) & 1;
    //if (!runComparaison(S, Destination, n, s, m))return;
    switch (op){
    case 0: {
        //MUl
       
        MUL(S, Destination, n, s, m,g);
        break;
    }
    case 1: {
        //MLA
      
        MLA(S, Destination, n, s, m,g);
        break;
    }
    case 2: {
        //UMAAL
        uint64_t results = (uint64_t)readRegister32(m,g) * (uint64_t)readRegister32(s,g)+ (uint64_t)readRegister32(Destination,g)+ (uint64_t)readRegister32(n,g);
        uint32_t lo = (uint32_t)(results & 0xFFFFFFFF);
        uint32_t hi = (uint32_t)((results >> 32) & 0xFFFFFFFF);

     

        // ARM encoding gives you RdLo and RdHi separately
        writeRegister32(n, lo,g);
        writeRegister32(Destination, hi,g);
        break;
    }
   
    case 4: {
        //UMLAL
        g->bus->totalCycles += (calcM(readRegister32(s, g), false) + 1);
        g->bus->lastCpuCycles += (calcM(readRegister32(s, g), false) + 1);
        uint64_t results = (uint64_t)readRegister32(m,g) * (uint64_t)readRegister32(s,g);
        uint32_t lo = (uint32_t)(results & 0xFFFFFFFF);
        uint32_t hi = (uint32_t)((results >> 32) & 0xFFFFFFFF);

        if (S) {
            g->arm->cpsr.Z = (results == 0);
            g->arm->cpsr.N = (results >> 63) & 1;  // top bit of 64-bit result
            g->arm->cpsr.C = 0;
        }

        // ARM encoding gives you RdLo and RdHi separately
        writeRegister32(n, lo, g);
        writeRegister32(Destination, hi, g);
       
        break;
    }
    case 5: {
        uint32_t high = readRegister32(Destination,g);
        uint32_t low = readRegister32(n,g);
        uint64_t HiLow = uint64_t(high) << 32 | (uint64_t)low;
        uint64_t results = (uint64_t)readRegister32(m,g) * (uint64_t)readRegister32(s,g) + HiLow;
        uint32_t lo = (uint32_t)(results & 0xFFFFFFFF);
        uint32_t hi = (uint32_t)((results >> 32) & 0xFFFFFFFF);

        if (S) {
            g->arm->cpsr.Z = (results == 0);
            g->arm->cpsr.N = (results >> 63) & 1;  // top bit of 64-bit result
            g->arm->cpsr.C = 0;
        }

        // ARM encoding gives you RdLo and RdHi separately
        writeRegister32(n, lo, g);
        writeRegister32(Destination, hi, g);
        /**/
        break;
    }
    case 6: {
        int64_t results = (int64_t)(int32_t)readRegister32(m,g) * (int64_t)(int32_t)readRegister32(s,g);
        uint32_t lo = (uint32_t)(results & 0xFFFFFFFF);
        uint32_t hi = (uint32_t)((results >> 32) & 0xFFFFFFFF);

        if (S) {
            g->arm->cpsr.Z = (results == 0);
            g->arm->cpsr.N = (results >> 63) & 1;  // top bit of 64-bit result
            g->arm->cpsr.C = 0;
        }

        // ARM encoding gives you RdLo and RdHi separately
        writeRegister32(n, lo, g);
        writeRegister32(Destination, hi, g);
        /*
         
        */
        break;
    }
    case 7: {
        int32_t high = (int32_t)readRegister32(Destination,g);
        int32_t low = (int32_t)readRegister32(n,g);
        int64_t HiLow = int64_t(high) << 32 | (int64_t)low;
        int64_t results = (int64_t)(int32_t)readRegister32(m,g) * (int64_t)(int32_t)readRegister32(s,g) + HiLow;
        uint32_t lo = (uint32_t)(results & 0xFFFFFFFF);
        uint32_t hi = (uint32_t)((results >> 32) & 0xFFFFFFFF);

        if (S) {
            g->arm->cpsr.Z = (results == 0);
            g->arm->cpsr.N = (results >> 63) & 1;  // top bit of 64-bit result
            g->arm->cpsr.C = 0;
        }

        // ARM encoding gives you RdLo and RdHi separately
        writeRegister32(n, lo, g);
        writeRegister32(Destination, hi, g);
        /*
        
        */
        break;
    }
    case 8: {
        int32_t op1 = (int32_t)readRegister32(m,g);
        int32_t op2 = (int32_t)readRegister32(s,g);
        int32_t op3 = (int32_t)readRegister32(n,g);
        //y is s and x is m , 0 for lower 16 and 1 for upper
        if (y) {
            op2 &= 0xFFFF0000;
        }
        else {
            op2 &= 0xFFFF;
        }
        if (x) {
            op1 &= 0xFFFF0000;
        }
        else {
            op1 &= 0xFFFF;
        }


        // if (n == 15)op3 += 4;
         //if (m == 15)op1 += 4;
         //if (s == 15)op2 += 4;
        int32_t data = op1 * op2 + op3;


       
        
        writeRegister32(Destination, (uint32_t)data, g);
        /*
        */
        break;
       
    }
    case 9: {
        int32_t op1 = (int32_t)readRegister32(m,g);
        int32_t op2 = (int32_t)readRegister32(s,g);
        int32_t op3;
        if (n == 0) {
            op3 = 0;
        }
        else {
            int32_t op3 = (int32_t)readRegister32(n,g);
        }
        //y is s and x is m , 0 for lower 16 and 1 for upper
        if (y) {
            op2 &= 0xFFFF0000;
        }
        else {
            op2 &= 0xFFFF;
        }



        // if (n == 15)op3 += 4;
         //if (m == 15)op1 += 4;
         //if (s == 15)op2 += 4;
        int32_t data = (op1 * op2) / 0x10000 + op3;

        writeRegister32(Destination, (uint32_t)data, g);
        break;
    }
    case 0xA: {
        int32_t op1 = (int32_t)readRegister32(m,g);
        int32_t op2 = (int32_t)readRegister32(s,g);

        int32_t high = (int32_t)readRegister32(Destination,g);
        int32_t low = (int32_t)readRegister32(n,g);
        int64_t HiLow = int64_t(high) << 32 | (int64_t)low;

        if (y) {
            op2 &= 0xFFFF0000;
        }
        else {
            op2 &= 0xFFFF;
        }
        if (x) {
            op1 &= 0xFFFF0000;
        }
        else {
            op1 &= 0xFFFF;
        }
        int64_t results = HiLow +op1*op2;
        uint32_t lo = (uint32_t)(results & 0xFFFFFFFF);
        uint32_t hi = (uint32_t)((results >> 32) & 0xFFFFFFFF);

        

        // ARM encoding gives you RdLo and RdHi separately
        writeRegister32(n, lo, g);
        writeRegister32(Destination, hi, g);

        break;
    }
    case 0xB: {
        int32_t op1 = (int32_t)readRegister32(m,g);
        int32_t op2 = (int32_t)readRegister32(s,g);
        
        //y is s and x is m , 0 for lower 16 and 1 for upper
        if (y) {
            op2 &= 0xFFFF0000;
        }
        else {
            op2 &= 0xFFFF;
        }
        if (x) {
            op1 &= 0xFFFF0000;
        }
        else {
            op1 &= 0xFFFF;
        }


        // if (n == 15)op3 += 4;
         //if (m == 15)op1 += 4;
         //if (s == 15)op2 += 4;
        int32_t data = op1 * op2;


        writeRegister32(Destination, (uint32_t)data, g);
        break;
    }
    default:
        break;
    }

}
void MUL(uint8_t S, uint8_t D, uint8_t n, uint8_t s, uint8_t m,GBA* g){
    
    uint32_t op1 = readRegister32(m,g);
    uint32_t op2 = readRegister32(s,g);
    g->bus->totalCycles += calcM(op2,false);
    g->bus->lastCpuCycles += calcM(op2,false);
   
    uint32_t data = op1 * op2;
    if (S) {
        g->arm->cpsr.Z=(data == 0);
        g->arm->cpsr.N = (data >> 31) & 1;
        //cpsr.C = 0;
    }
    
    writeRegister32(D, data,g);
    return;
}
void MLA(uint8_t S, uint8_t D, uint8_t n, uint8_t s, uint8_t m,GBA* g){
   
    uint32_t op1 = readRegister32(m,g);
    uint32_t op2 = readRegister32(s,g);
    uint32_t op3 = readRegister32(n,g);
    g->bus->totalCycles += (calcM(op2,false) + 1);
    g->bus->lastCpuCycles += (calcM(op2,false) + 1);
    
   // if (n == 15)op3 += 4;
    //if (m == 15)op1 += 4;
    //if (s == 15)op2 += 4;
    uint32_t data = op1 * op2 + op3;
    if (S) {
        g->arm->cpsr.Z = (data == 0);
        g->arm->cpsr.N = (data >> 31) & 1;
        //cpsr.C = 0;
    }
   
    writeRegister32(D, data,g);
   
    return;
}
void printFunc(GBA* g){
  
    std::cout << "R vals:" << '\n';
    for (int i = 0; i < 16; i++){
        std::cout << g->arm->cpuRegisters.Register[i] << '\n';

    }
    std::cout << "R_Fiq values:" << '\n';
    for (int i = 0; i < 7; i++) {
        std::cout << g->arm->cpuRegisters.RFIQ[i] << '\n';

    }
    std::cout << "R_SVC values:" << '\n';
    for (int i = 0; i < 2; i++) {
        std::cout << g->arm->cpuRegisters.RSVC[i] << '\n';

    }
    std::cout << "R_ABT values:" << '\n';
    for (int i = 0; i < 2; i++) {
        std::cout << g->arm->cpuRegisters.RABT[i] << '\n';
    }
    std::cout << "R_IRQ values:" << '\n';
    for (int i = 0; i < 2; i++) {
        std::cout << g->arm->cpuRegisters.RIRQ[i] << '\n';

    }
    std::cout << "R_Und values:" << '\n';
    for (int i = 0; i < 2; i++) {
        std::cout << g->arm->cpuRegisters.RUND[i] << '\n';

    }
   std::cout << "SPSR values:" << '\n';
    for (int i = 0; i < 5; i++) {
        std::cout << g->arm->cpuRegisters.SPSR[i] << '\n';
  
    }
    uint32_t d = packCPSR(g);
    std::cout << "CPSR values:" << '\n';
    std::cout << d << '\n';
}
void cycle(GBA* g) {
    pipelineTick(g);
    if (g->bus->ioR.IME && (g->bus->ioR.IE & g->bus->ioR.IF) != 0) {
        enterIRQ(g);
    }
    g->bus->totalCycles++;
    g->bus->lastCpuCycles++;


}
void runCycle(GBA* g){
    cycle(g);
    tickTimers(g, g->bus->lastCpuCycles);
    g->bus->lastCpuCycles = 0;
}
void runNCycles(int n, GBA* g){
    for (int i = 0; i < n; i++){
        cycle(g);
        tickTimers(g, g->bus->lastCpuCycles);
        g->bus->lastCpuCycles = 0;


    }
}
void runFrame(GBA* g){
}
bool runComparaison(uint8_t S, uint8_t D, uint8_t n, uint8_t s, uint8_t m){
    if(D == m)return false;
   
   

    return true;
}
void updateMode(GBA* g){
    
    uint8_t  mode = (g->arm->cpsr.mode4 << 4) | (g->arm->cpsr.mode3 << 3) | (g->arm->cpsr.mode2 << 2) | (g->arm->cpsr.mode1 << 1) | g->arm->cpsr.mode0;
    switch (mode){
    case 0x10:{
        g->arm->cpuRegisters.cMode = USER;
        break;
    }
    case 0x11: {
        g->arm->cpuRegisters.cMode = FIQ;
        break;
    }
    case 0x12: {
        g->arm->cpuRegisters.cMode = IRQ;
        break;
    }
    case 0x13: {
        g->arm->cpuRegisters.cMode = SWI;
        break;
    }
    case 0x17: {
        g->arm->cpuRegisters.cMode = ABORT;
        break;
    }
    case 0x1B: {
        g->arm->cpuRegisters.cMode = UNDFIND;
        break;
    }
    case 0x1F: {
        g->arm->cpuRegisters.cMode = SYSTEM;
        break;
    }
    default: {
        
        break;
    }
    }
}
void updateModeCpsr(uint8_t m4, uint8_t m3, uint8_t m2, uint8_t m1, uint8_t m0,GBA* g){
    g->arm->cpsr.mode4 = m4;
    g->arm->cpsr.mode3 = m3;
    g->arm->cpsr.mode2 = m2;
    g->arm->cpsr.mode1 = m1;
    g->arm->cpsr.mode0 = m0;
    updateMode(g);
}
bool isMultiply(uint32_t o){
    const uint32_t multiplyFormat = 0x00000090;
    const uint32_t formatMask = 0x0F8000F0;
    const uint32_t multiplyLongFormat = 0x800090;
    uint32_t masked = o & formatMask;

    return masked == multiplyFormat || masked == multiplyLongFormat;
}
bool isBBL(uint32_t o){
    const uint32_t formatMask = 0x0F000000;
    const uint32_t branchFormat = 0x0A000000;
    const uint32_t BLFormat = 0x0B000000;
    uint32_t masked = o & formatMask;
    return masked == branchFormat || masked == BLFormat;
}
void bbl(uint32_t o,GBA*g){
    uint8_t op = (o >> 24) & 0x1;
    int32_t imm24 = o & 0x00FFFFFF;             // 24-bit signed immediate

    // Sign extend
    if (imm24 & 0x00800000) {
        imm24 |= 0xFF000000;
    }

    int32_t offset = imm24 << 2;
    if (!conditionField(o,g))return;
    uint32_t pc = readRegister32(PC,g);
    switch (op){
    case 0: {
        uint32_t pcResult = pc + offset;
        writeRegister32(PC, pcResult,g);
        //flush the Pipeline
       
        break;
    }
    case 1: {
        uint32_t pcResult = pc + offset;
        writeRegister32(14, pc-4,g);
        writeRegister32(PC, pcResult,g);
        
        break;
    }
    default:
        break;
    }

}
bool isBBE(uint32_t o){
    const uint32_t formatMask = 0x12FFF10;
    const uint32_t BBEFormat = 0xFFFFFF0;
    uint32_t masked = o & BBEFormat;
    return masked == formatMask;
}
void bbe(uint32_t o,GBA* g){
    if (!conditionField(o,g))return;
    uint8_t op = (o >> 4) & 3;
    uint8_t n = o & 15;
    uint32_t Rn = readRegister32(n,g);
    writeRegister32(PC, Rn,g);
    g->arm->cpsr.T = (Rn & 1);

}
bool isBlockTransfer(uint32_t o){
    const uint32_t formatMask = 0xE000000;
    uint32_t masked = o & formatMask;
    return masked == 0x8000000;
}
void blockTransfer(uint32_t o,GBA* g){
    bool P = (o >> 24) & 1;
    bool U = (o >> 23) & 1;
    bool S = (o >> 22) & 1;
    bool W = (o >> 21) & 1;
    bool L = (o >> 20) & 1;

    uint8_t Rn = (o >> 16) & 0xF;
    uint16_t regCount = o & 0xFFFF;

    uint32_t base = readRegister32(Rn,g);
    ;  // how many regs to transfer

    // Starting address depends on P/U
    uint32_t startAddr;
    if (U) {
        // increment
        startAddr = P ? (base + 4) : base;
    }
    else {
        // decrement
        startAddr = P ? (base - 4 * regCount) : (base - 4 * regCount + 4);
    }

    uint32_t addr = startAddr;

    for (int r = 0; r < 16; r++) {
        if (regCount & (1 << r)) {
            if (!L) {
                // Store
                write32(addr, readRegister32(r,g),g);
            }
            else {
                // Load
                uint32_t val = read32(addr,g);
                if (r == 15) {
                    if (S) {
                        // LDM with S and PC  restore CPSR from SPSR
                        uint32_t temp = readSPSR(0,g);
                        loadCPSR(temp,g);
                    }
                  writeRegister32(PC,val,g);  // load into PC
                }
                else {
                    writeRegister32(r, val,g);
                }
            }
            addr += 4;
        }
    }

    if (W) {
        // Update base register
        if (U) base += regCount * 4;
        else   base -= regCount * 4;
        writeRegister32(Rn, base,g);
    }
}
void swe(uint32_t o,GBA* g){
    if (!conditionField(o,g))return;
    uint32_t pc = readRegister32(PC,g) - 4;
    uint32_t packedCpsr = packCPSR(g);
    updateModeCpsr(1, 0, 0, 1, 1,g);
    writeRegister32(14, pc,g);
    writeSPSR(packedCpsr, 1, g);
    writeRegister8(PC, 0x08,g);
}
bool isUndifed(uint32_t o){
    const uint32_t undefinedFormat = 0x6000010;
    const uint32_t formatMask = 0xE000010;
    uint32_t masked = o & formatMask;
    return masked == undefinedFormat;
}
void undefied(uint32_t o){
}
bool isSingleDTransfer(uint32_t o){
    return (o& 0xC000000) == 0x4000000;
}
void singleDTransfer(uint32_t o,GBA* g){
    bool I = (o >> 25) & 1;
    bool P = (o>> 24) & 1;
    bool U = (o>> 23) & 1;
    bool B = (o>> 22) & 1;
    bool W = (o>> 21) & 1;
    bool L = (o>> 20) & 1;

    uint8_t Rn = (o>> 16) & 0xF;
    uint8_t Rd = (o>> 12) & 0xF;

    uint32_t offset;
    if (!I) {
        offset = o& 0xFFF; // 12-bit immediate
    }
    else {
        // register offset with optional shift
        uint8_t shiftType = (o>> 5) & 3;
        uint8_t shiftAmount = (o>> 7) & 0x1F;
        uint8_t Rm = o& 0xF;
        uint32_t value = readRegister32(Rm,g);
        switch (shiftType) {
        case 0: offset = value << shiftAmount; break;   // LSL
        case 1: offset = value >> shiftAmount; break;   // LSR
        case 2: offset = (int32_t)value >> shiftAmount; break; // ASR
        case 3: offset = ror(value, shiftAmount); break; // ROR
        }
    }

    uint32_t base = readRegister32(Rn,g);
    uint32_t address;

    if (P) {
        // pre-index
        address = U ? (base + offset) : (base - offset);
        if (W) writeRegister32(Rn, address,g);
    }
    else {
        // post-index
        address = base;
        uint32_t newBase = U ? (base + offset) : (base - offset);
        writeRegister32(Rn, newBase,g); // writeback always
    }

    if (L) {
        // LDR
        if (B) {
            uint8_t data = read8(address,g);
            writeRegister8(Rd, data,g);
        }
        else {
            uint32_t data = read32(address, g);
            writeRegister32(Rd, data,g);
        }
    }
    else {
        // STR
        if (B) {
            write8(address, readRegister8(Rd,g),g);
        }
        else {
            write32(address, readRegister32(Rd,g),g);
        }
    }
}
void armALU(uint32_t o,GBA* g){
    if (!conditionField(o, g))return;
    uint8_t I = (o >> 25) & 1;
    uint8_t op = (o >> 21) & 15;
    uint8_t S = (o >> 20) & 1;
    uint8_t n = (o >> 16) & 15;
    uint8_t d = (o >> 12) & 15;
    uint32_t originalValue = readRegister32(n,g);
    uint32_t Op3 = 0;
    uint32_t Operand2 = 0;
    uint8_t carry_out = g->arm->cpsr.C;  // default carry if unchanged

    if (I == 0) {
        // Register form
        uint8_t Rm = o & 0xF;
        uint32_t value = readRegister32(Rm,g);

        uint8_t R = (o >> 4) & 1;
        uint8_t shiftType = (o >> 5) & 3;

        if (R == 0) {
            // Shift by immediate
            uint8_t shiftAmount = (o >> 7) & 0x1F;

            switch (shiftType) {
            case 0: // LSL
                if (shiftAmount == 0) {
                    Operand2 = value;
                }
                else {
                    Operand2 = value << shiftAmount;
                    g->arm->cpsr.C = (value >> (32 - shiftAmount)) & 1;
                }
                break;
            case 1: // LSR
                if (shiftAmount == 0) shiftAmount = 32;
                Operand2 = value >> shiftAmount;
                g->arm->cpsr.C = (value >> (shiftAmount - 1)) & 1;
                break;
            case 2: // ASR
                if (shiftAmount == 0) shiftAmount = 32;
                Operand2 = (int32_t)value >> shiftAmount;
                g->arm->cpsr.C = (value >> (shiftAmount - 1)) & 1;
                break;
            case 3: // ROR / RRX
                if (shiftAmount == 0) {
                    // RRX (rotate right through carry)
                    Operand2 = (g->arm->cpsr.C << 31) | (value >> 1);
                    g->arm->cpsr.C = value & 1;
                }
                else {
                    Operand2 = (value >> shiftAmount) | (value << (32 - shiftAmount));
                    g->arm->cpsr.C = (value >> (shiftAmount - 1)) & 1;
                }
                break;
            }
        }
        else {
            // Shift by register
            g->bus->totalCycles++;
            g->bus->lastCpuCycles++;
            uint8_t Rs = (o >> 8) & 0xF;
            uint32_t shiftAmount = readRegister8(Rs,g);

            switch (shiftType) {
            case 0: // LSL
                if (shiftAmount == 0) Operand2 = value;
                else if (shiftAmount < 32) {
                    Operand2 = value << shiftAmount;
                    g->arm->cpsr.C = (value >> (32 - shiftAmount)) & 1;
                }
                else if (shiftAmount == 32) {
                    Operand2 = 0;
                    g->arm->cpsr.C = value & 1;
                }
                else {
                    Operand2 = 0;
                    g->arm->cpsr.C = 0;
                }
                break;
            case 1: // LSR
                if (shiftAmount == 0) Operand2 = value;
                else if (shiftAmount < 32) {
                    Operand2 = value >> shiftAmount;
                    g->arm->cpsr.C = (value >> (shiftAmount - 1)) & 1;
                }
                else if (shiftAmount == 32) {
                    Operand2 = 0;
                    g->arm->cpsr.C = (value >> 31) & 1;
                }
                else {
                    Operand2 = 0;
                    g->arm->cpsr.C = 0;
                }
                break;
            case 2: // ASR
                if (shiftAmount == 0) Operand2 = value;
                else if (shiftAmount < 32) {
                    Operand2 = (int32_t)value >> shiftAmount;
                    g->arm->cpsr.C = (value >> (shiftAmount - 1)) & 1;
                }
                else {
                    Operand2 = (value & 0x80000000) ? 0xFFFFFFFF : 0;
                    g->arm->cpsr.C = (value >> 31) & 1;
                }
                break;
            case 3: // ROR
                shiftAmount &= 31;
                if (shiftAmount == 0) Operand2 = value;
                else {
                    Operand2 = (value >> shiftAmount) | (value << (32 - shiftAmount));
                    g->arm->cpsr.C = (value >> (shiftAmount - 1)) & 1;
                }
                break;
            }
        }
    }
    else {
        // Immediate form: rotate right 2*imm4
        uint8_t rotate = ((o >> 8) & 0xF) * 2;
        uint32_t imm8 = o & 0xFF;
        imm8 = (imm8 >> rotate) | (imm8 << (32 - rotate));
        Operand2 = imm8;
        if (rotate != 0) g->arm->cpsr.C = (Operand2 >> 31) & 1;
    }
    switch (op) {
    case 0: {
        uint32_t results = originalValue & Operand2;
        if (S){
            g->arm->cpsr.N = (results >> 31) & 1;
            g->arm->cpsr.Z = (results == 0);

        }
        writeRegister32(d, results,g);
        break;
    }
    case 1: {
        uint32_t results = originalValue ^ Operand2;
        if(S){
            g->arm->cpsr.N = (results >> 31) & 1;
            g->arm->cpsr.Z = (results == 0);
        }
        
        break;
    }
    case 2: {
        
        uint32_t result = originalValue - Operand2;
        
        if (S) {
            g->arm->cpsr.N = (result >> 31) & 1;
            g->arm->cpsr.C = (originalValue >= Operand2 );
            g->arm->cpsr.Z = (result == 0);
            
        }
        writeRegister32(d, result, g);
        break;
    }
    case 3: {
        uint32_t result = Operand2 - originalValue;

        if (S){
            g->arm->cpsr.N = (Operand2 >> 31) & 1;
            g->arm->cpsr.C = (Operand2 >= originalValue);
            g->arm->cpsr.Z = (result == 0);
        }
        writeRegister32(d, result, g);
        break;
    }
    case 4: {
        uint32_t result = originalValue + Operand2;

        if (S)
        {
            g->arm->cpsr.N = (originalValue >> 31) & 1;
            g->arm->cpsr.C = (result < originalValue);
            g->arm->cpsr.Z = (result == 0);
        }
        writeRegister32(d, result, g);
        break;
    }
    case 5: {
        uint64_t wide = (uint64_t)originalValue + (uint64_t)Operand2 + (uint64_t)g->arm->cpsr.C;
        uint32_t results = originalValue + Operand2 + g->arm->cpsr.C;
        if(S){
           g->arm->cpsr.Z = (results == 0);
           g->arm->cpsr.C = (wide >> 32)& 1;
           g->arm->cpsr.V = ((int32_t)results < (int32_t)originalValue);
           g->arm->cpsr.N = (results >> 31) & 1;
        }
        writeRegister32(d, results, g);
        break;
    }
    case 6: {
        
        uint8_t carryBefore = g->arm->cpsr.C;
       
        uint32_t results = originalValue - Operand2 + g->arm->cpsr.C - 1;
        if (S)
        {
            g->arm->cpsr.N = (results >> 31) & 1;
            g->arm->cpsr.Z = (results == 0);
            g->arm->cpsr.C = (originalValue >= (uint64_t)Operand2 + carryBefore);
            g->arm->cpsr.V = ((int32_t)results > (int32_t)originalValue);
        }
        writeRegister32(d, results, g);
        break;
    }
    case 7: {
        uint8_t carryBefore = g->arm->cpsr.C;
        uint32_t results = Operand2 - originalValue + g->arm->cpsr.C -1;
        if(S){
            g->arm->cpsr.Z = (results == 0);
            g->arm->cpsr.C = (Operand2 >= (uint64_t)originalValue + carryBefore);
            g->arm->cpsr.V = ((int32_t)results > (int32_t)Operand2);
            g->arm->cpsr.N = (results >> 31) & 1;
        }
        writeRegister32(d, results, g);
        break;
    }
    case 8: {
        uint32_t results = originalValue & Operand2;
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        break;
    }
    case 9: {
        uint32_t results = originalValue ^ Operand2;
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);

        break;
    }
    case 0xA: {
        uint32_t results = originalValue - Operand2;
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = (originalValue >= Operand2);
        g->arm->cpsr.V = ((int32_t)results > (int32_t)originalValue);
        g->arm->cpsr.N = (results >> 31) & 1;
        break;
    }
    case 0xB: {
        uint32_t results = originalValue + Operand2;
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = (Operand2 < originalValue);
        g->arm->cpsr.V = ((int32_t)results < (int32_t)originalValue);
        g->arm->cpsr.N = (results >> 31) & 1;
        break;
    }
    case 0xC: {
        uint32_t results = originalValue | Operand2;
        if (S) {
            g->arm->cpsr.N = (results >> 31) & 1;
            g->arm->cpsr.Z = (results == 0);
       }
        writeRegister32(d, results, g);
        break;
    }
    case 0xD: {
        
        if (S)
        {
            g->arm->cpsr.N = (Operand2 >> 31) & 1;
            g->arm->cpsr.Z = (Operand2 == 0);
        }
        
        writeRegister32(d, Operand2, g);
        break;
    }
    case 0xE: {
        uint32_t results = originalValue & ~Operand2;
        if(S){
           
             g->arm->cpsr.N = (results >> 31) & 1;
             g->arm->cpsr.Z = (results == 0);
        }
        writeRegister32(d, results, g);
        break;
    }
    case 0xF: {
        uint32_t results = ~Operand2;
        if (S)
        {
             g->arm->cpsr.N = (results >> 31) & 1;
             g->arm->cpsr.Z = (results == 0);
        }
        writeRegister32(d, results, g);
        break;
    }
    default:
        break;
    }

}
void pcrTransfer(uint32_t o,GBA* g){
    if (!conditionField(o,g))return;
    uint8_t I = (o >> 25) & 1;
    uint8_t psr = (o >> 22) & 1;
    uint8_t op = (o >> 21) & 1;
    switch (op){
    case 0: {
        uint8_t d = (o >> 12) & 15;
        if (psr) {
            if (g->arm->cpuRegisters.cMode == USER || g->arm->cpuRegisters.cMode == SYSTEM)return;
            uint32_t data = readSPSR(8,g);
            writeRegister32(d, data,g);
        }
        else {
            uint32_t data = packCPSR(g);
            writeRegister32(d, data, g);
        }
        break;
    }
    case 1: {
        uint8_t f = (o >> 19) & 1;
        uint8_t s = (o >> 18) & 1;
        uint8_t x = (o >> 17) & 1;
        uint8_t c = (o >> 16) & 1;
        uint32_t nn;
      
        if (I) {
            uint32_t imm = o & 0xFF;
            uint8_t shiftAmount= (o >> 8) & 15;
            shiftAmount *= 2;
            nn = (imm >> shiftAmount) | (imm << (32 - shiftAmount));
            
        }
        else {
            uint8_t temp = o & 15;
            nn = readRegister32(temp,g);
        }
        if (f) {
            g->arm->cpsr.N = (nn >> 31) & 1;
            g->arm->cpsr.Z = (nn >> 30) & 1;
            g->arm->cpsr.C = (nn >> 29) & 1;
            g->arm->cpsr.V = (nn >> 28) & 1;
        }
        if (c) {
            // Can't change control bits in USER mode
            if (g->arm->cpuRegisters.cMode == USER) return;

            uint32_t val = nn;  // nn is the rotated immediate

            g->arm->cpsr.I = (val >> 7) & 1;
            g->arm->cpsr.F = (val >> 6) & 1;

            // T bit: switch between ARM and Thumb mode
            g->arm->cpsr.T = (val >> 5) & 1;

            // Mode bits
            g->arm->cpsr.mode4 = (val >> 4) & 1;
            g->arm->cpsr.mode3 = (val >> 3) & 1;
            g->arm->cpsr.mode2 = (val >> 2) & 1;
            g->arm->cpsr.mode1 = (val >> 1) & 1;
            g->arm->cpsr.mode0 = val & 1;

            // optionally: switch banked registers if mode changed
            updateMode(g);
            
        }
        
        break;
    }
    default:
        break;
    }
}
void halfTransfer(uint32_t instr,GBA* g)
{
    bool P = (instr >> 24) & 1;
    bool U = (instr >> 23) & 1;
    bool I = (instr >> 22) & 1;
    bool W = (instr >> 21) & 1;
    bool L = (instr >> 20) & 1;

    uint8_t Rn = (instr >> 16) & 0xF;
    uint8_t Rd = (instr >> 12) & 0xF;
    uint8_t op = (instr >> 5) & 0x3;

    uint32_t offset;
    if (I == 0) {
        // register offset
        uint8_t Rm = instr & 0xF;
        offset = readRegister32(Rm,g);
    }
    else {
        // immediate offset (8 bits split)
        offset = ((instr >> 8) & 0xF) << 4 | (instr & 0xF);
    }

    uint32_t base = readRegister32(Rn,g);
    uint32_t address;

    if (P) {
        // pre-index
        address = U ? (base + offset) : (base - offset);
        if (W) writeRegister32(Rn, address, g);
    }
    else {
        // post-index
        address = base;
        uint32_t newBase = U ? (base + offset) : (base - offset);
        writeRegister32(Rn, newBase,g);
    }

    if (!L) {
        // store
        if (op == 0b01) { // STRH
            write16(address, readRegister32(Rd,g),g);
        }
        else {
            // undefined for store with op != 01
        }
    }
    else {
        // load
        switch (op) {
        case 0b01: { // LDRH
            uint16_t val = read16(address,g);
            writeRegister16(Rd, val,g);
            break;
        }
        case 0b10: { // LDRSB
            int8_t val = (int8_t)read8(address,g);
            writeRegister32(Rd, (int32_t)val,g);
            break;
        }
        case 0b11: { // LDRSH
            int16_t val = (int16_t)read16(address,g);
            writeRegister32(Rd, (int32_t)val, g);
            break;
        }
        default:
            // op == 00 with L=1 is undefined
            break;
        }
    }
}
void SWP(uint32_t instr,GBA* g){
    uint8_t b = (instr >> 22) & 1;
    uint8_t n = (instr >> 16) & 0xF;
    uint8_t d = (instr >> 12) & 0xF;
    uint8_t m = instr & 0xF;
    uint32_t rn = readRegister32(n,g);
    writeRegister32(d, rn,g);
    writeRegister32(n, readRegister32(m, g),g);
}
uint32_t ror(uint32_t shift, uint32_t amount){
    return (shift >> amount) | (shift << (32 - amount));
  
}
void msr(uint16_t t,GBA* g){
    uint8_t op = (t >> 11) & 3;
    uint8_t offset = (t >> 6) & 0x1f;
    uint8_t s = (t >> 3) & 7;
    uint8_t d = t & 7;
    switch (op){
    case 0: {
        uint32_t data = readRegister32(s,g);
        uint32_t result = data << offset;
        if (offset != 0) {
            g->arm->cpsr.C = (data << (offset - 1)) & 1;
       }
        g->arm->cpsr.N = (result>>31) & 1;
        
        g->arm->cpsr.Z = (result == 0);
        writeRegister32(d, result,g);
       
        break;
    }
    case 1: {
       // uint64_t result = cpuRegisters.Register[s] << offset;
        uint32_t data = readRegister32(s,g);
        if (offset == 0) offset = 32;
        uint32_t result =data >> offset;
        g->arm->cpsr.C = (data >> (offset - 1)) & 1;
        g->arm->cpsr.N = (result >> 31) & 1;
        g->arm->cpsr.Z = (result == 0);
        writeRegister32(d, result, g);
        break;
    }
    case 2: {
        uint32_t value = readRegister32(s,g);
        uint32_t signMask = value & 0x80000000;
        if (offset == 0) offset = 32;
        for (int i = 0; i < offset; i++) {
            value = value >> 1;
            if (signMask) value |= 0x80000000; 
        }
        g->arm->cpsr.N = (value >> 31)& 1;
        g->arm->cpsr.Z = (value == 0);
        g->arm->cpsr.C = (value >> (offset - 1)) & 1;
        writeRegister32(d, value, g);
        break;
    }
   
    }

}
void addSub(uint16_t t,GBA* g){
    uint8_t op = (t >> 9) & 3;
    uint8_t n = (t >> 6) & 7;
    uint8_t s = (t >> 3) & 7;
    uint8_t d = t & 7;
    uint32_t originalValue = readRegister32(s,g);
    switch (op)
    {
    case 0: {
        //uint32_t originalValue = cpuRegisters.Register[s];
        uint32_t results = originalValue + readRegister32(n,g);
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = (readRegister32(n,g) < originalValue);
        g->arm->cpsr.V = ((int32_t)results < (int32_t)originalValue);
        g->arm->cpsr.N = (results >> 31) & 1;
        writeRegister32(d, results, g);
        break;
    }
    case 1: {
       // uint32_t originalValue = cpuRegisters.Register[s];
        uint32_t results = originalValue - readRegister32(n,g);
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = (readRegister32(n,g) <= originalValue);
        g->arm->cpsr.V = ((int32_t)results > (int32_t)originalValue);
        g->arm->cpsr.N = (results >> 31) & 1;
        writeRegister32(d, results, g);
        break;
    }
    case 2: {
       // uint32_t originalValue = cpuRegisters.Register[s];
        uint32_t results = originalValue + n;
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = (n < originalValue);
        g->arm->cpsr.V = ((int32_t)results < (int32_t)originalValue);
        g->arm->cpsr.N = (results >> 31) & 1;
        writeRegister32(d, results, g);
        
        break;
    }
    case 3: {
        
        uint32_t results = originalValue - n;
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = (n <= originalValue);
        g->arm->cpsr.V = ((int32_t)results > (int32_t)originalValue);
        g->arm->cpsr.N = (results >> 31) & 1;
        writeRegister32(d, results, g);
        break;
    }
    default:
        break;
    }

}
void mcasi(uint16_t t,GBA* g){
    uint8_t op = (t >> 11) & 3;
    uint8_t d = (t >> 8) & 7;
    uint8_t n = t & 0xFF;
    uint32_t originalValue = readRegister32(d,g);
    switch (op){
    case 0: {
        g->arm->cpsr.Z = (n == 0);
        g->arm->cpsr.N = (n >> 7) & 1;
        writeRegister32(d, n,g);
      
        break;
    }
    case 1: {
        
        uint32_t results = originalValue - n;
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = (n <= originalValue);
        g->arm->cpsr.V = ((int32_t)results > (int32_t)originalValue);
        g->arm->cpsr.N = (results >> 31) & 1;
        break;
    }
    case 2: {
        
        uint32_t results =originalValue + n;
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = (readRegister32(n,g) < originalValue);
        g->arm->cpsr.V = ((int32_t)results < (int32_t)originalValue);
        g->arm->cpsr.N = (results >> 31) & 1;
        writeRegister32(d, results, g);
       
        break;
    }
    case 3: {
       
        uint32_t results = originalValue - n;
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = (readRegister32(n,g) <= originalValue);
        g->arm->cpsr.V = ((int32_t)results > (int32_t)originalValue);
        g->arm->cpsr.N = (results >> 31) & 1;
        writeRegister32(d, results, g);
        break;
    }
    default:
        break;
    }
}
void alu(uint16_t t,GBA* g){
    uint8_t op = (t >> 6) &15;
    uint8_t s = (t >> 3) & 7;
    uint8_t d = t & 7;
    uint32_t originalValue = readRegister32(d,g);
    switch (op){
    case 0: {
        uint32_t results = originalValue & readRegister32(s,g);
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        writeRegister32(d, results, g);
        break;
    }
    case 1: {
        uint32_t results = originalValue ^ readRegister32(s,g);
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        writeRegister32(d, results, g);
        break;
    }
    case 2: {
        uint8_t offset = readRegister8(s,g);
        uint32_t result = originalValue << offset;
        if (offset != 0) {
            g->arm->cpsr.C = (result << (offset - 1)) & 1;
        }
        g->arm->cpsr.N = (originalValue >> 31) & 1;

        g->arm->cpsr.Z = (result == 0);
        writeRegister32(d, result, g);
        break;
    }
    case 3: {
        uint8_t offset = readRegister8(s,g);
        uint32_t data = readRegister32(d,g);
        if (offset == 0) offset = 32;
        uint32_t result = data >> offset;
        g->arm->cpsr.C = (result >> (offset - 1)) & 1;
        g->arm->cpsr.N = (result >> 31) & 1;
        g->arm->cpsr.Z = (result == 0);
        writeRegister32(d, result, g);
        break;
    }
    case 4: {
        uint8_t offset = readRegister8(s,g);
        uint32_t value = readRegister32(d,g);
        uint32_t signMask = value & 0x80000000;
        if (offset == 0) offset = 32;
        for (int i = 0; i < offset; i++) {
            value = value >> 1;
            if (signMask) value |= 0x80000000;
        }
        g->arm->cpsr.N = (value >> 31) & 1;
        g->arm->cpsr.Z = (value == 0);
        g->arm->cpsr.C = (value >> (offset - 1)) & 1;
        writeRegister32(d, value, g);
        break;
    }
    case 5: {
        uint32_t results = originalValue + readRegister32(s,g) + g->arm->cpsr.C;
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = ((readRegister32(s,g)+ g->arm->cpsr.C) < originalValue);
        g->arm->cpsr.V = ((int32_t)results < (int32_t)originalValue);
        g->arm->cpsr.N = (results >> 31) & 1;
        writeRegister32(d, results, g);
        break;
    }
    case 6: {
        uint32_t results = originalValue - readRegister32(s,g) - g->arm->cpsr.C;
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = ((readRegister32(s,g)- g->arm->cpsr.C) <= originalValue);
        g->arm->cpsr.V = ((int32_t)results > (int32_t)originalValue);
        g->arm->cpsr.N = (results >> 31) & 1;
        writeRegister32(d, results, g);
        break;
    }
    case 7: {
        uint32_t results = originalValue;
        uint8_t offset = readRegister8(s,g);
        uint32_t val = 0;
        for (int i = 0; i < offset; i++){
             val = results & 1;
            results >>= 1;
            results |= (val << 31);
        }
        if (offset != 0){
            g->arm->cpsr.C = val;
        }
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        writeRegister32(d, results, g);
        break;
    }
    case 8: {
        uint32_t results = originalValue & readRegister32(s,g);
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        break;
    }
    case 9: {
        uint32_t results = 0 - readRegister32(s,g);
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = (readRegister32(s,g) <= 0);
        g->arm->cpsr.V = ((int32_t)results == INT32_MIN);
        g->arm->cpsr.N = (results >> 31) & 1;
        writeRegister32(d, results, g);

        break;
    }
    case 0xA: {
        uint32_t results = originalValue - readRegister32(s,g);
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = (readRegister32(s,g) <= originalValue);
        g->arm->cpsr.V = ((int32_t)results > (int32_t)originalValue);
        g->arm->cpsr.N = (results >> 31) & 1;
        break;
    }
    case 0xB: {
        uint32_t results = originalValue + readRegister32(s,g);
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = (readRegister32(s,g) < originalValue);
        g->arm->cpsr.V = ((int32_t)results < (int32_t)originalValue);
        g->arm->cpsr.N = (results >> 31) & 1;
        break;
    }
    case 0xC: {
        uint32_t results = originalValue | readRegister32(s,g);
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        writeRegister32(d, results, g);
        break;
    }
    case 0xD: {
        uint32_t results = originalValue * readRegister32(s,g);
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        writeRegister32(d, results, g);
        break;
    }
    case 0xE: {
        uint32_t results = originalValue & ~readRegister32(s,g);
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        writeRegister32(d, results, g);
        break;
    }
    case 0xF: {
        uint32_t results = ~readRegister32(s,g);
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        writeRegister32(d, results, g);
        break;
    }
    default:
        break;
    }
}
void hrbe(uint16_t t,GBA* g){
    
    uint8_t op = (t >> 8) & 3;
    uint8_t msbd = (t >> 7) & 1;
    uint8_t msbs = (t >> 6) & 1;;
    uint8_t s = ((msbs << 3) | ((t >> 3) & 0x7));
    uint8_t d = ((msbd << 3) | (t & 0x7));
   
    
    uint32_t rs = readRegister32(s,g);
    if (s == 15)rs += 4;
    uint32_t rd = readRegister32(d,g);
    if (d == 15)rd += 4;
   
    switch (op){
    case 0: {
        uint32_t results = rd + rs;
        
        writeRegister32(d, results, g);
        break;
    }
    case 1: {
        uint32_t results = rd - rs;
        g->arm->cpsr.Z = (results == 0);
        g->arm->cpsr.C = (rs <= rd);
        g->arm->cpsr.V = ((int32_t)results > (int32_t)rd);
        g->arm->cpsr.N = (results >> 31) & 1;
        break;
    }
    case 2: {
        writeRegister32(d, rs, g);
        break;
    }
    case 3: {
        //BX
        if (msbd) {
            
            writeRegister32(14, readRegister32(PC,g) + 2, g);
        }
        if ((rs & 1)== 0) {
            g->arm->cpsr.T = 0;
        }
        
        writeRegister32(PC, rs & 0xFFFFFFFE, g);

        break;
    }
  
    default:
        break;
    }
}
void lpc(uint16_t t,GBA* g){
    uint8_t d = (t >> 8) & 7;
    uint8_t nn = t & 0xFF;
    nn *= 4;
    uint32_t pc = readRegister32(PC,g) + 4;
    
    writeRegister32(d, pc + nn, g);

}
void lsro(uint16_t t,GBA* g){
    uint8_t op = (t >> 10) & 3;
    uint8_t o = (t >> 6) & 7;
    uint8_t b = (t >> 3) & 7;
    uint8_t d = t & 7;
    uint32_t ro = readRegister32(o,g);
    uint32_t rb = readRegister32(b,g);
    uint32_t rd = readRegister32(d,g);
    switch (op) {
    case 0: {
        //todo
        write32(rb + ro, d, g);
        break;
    }
    case 1: {
        //todo
        write8(rb + ro, d, g);
        break;
    }
    case 2: {
        
        writeRegister32(d, rb + ro, g);
        break;
    }
    case 3: {
        writeRegister8(d, rb + ro, g);
        break;
    }
    }
}
void lshalfword(uint16_t t,GBA* g){
    uint8_t op = (t >> 10) & 3;
    uint8_t o = (t >> 6) & 7;
    uint8_t b = (t >> 3) & 7;
    uint8_t d = t & 7;
    uint32_t ro = readRegister32(o,g);
    uint32_t rb = readRegister32(b,g);
    uint32_t rd = readRegister32(d,g);
    switch (op) {
    case 0: {
        //todo
        write16(rb + ro, d, g);
        break;
    }
    case 1: {
        uint32_t value = (rb + ro) & 0xFF;
        if ((value >> 7) & 1) {
            value |= 0xFFFFFF00;
        }
        writeRegister32(d, value, g);
        break;
    }
    case 2: {
        writeRegister16(d, rb + ro, g);
        break;
       
    }
    case 3: {
        uint32_t value = (rb + ro) & 0xFFFF;
        if ((value >> 15) & 1) {
            value |= 0xFFFF0000;
        }
        writeRegister32(d, value, g);
        break;
    }
    }

}
void lsio(uint16_t t,GBA* g) {
    uint8_t op = (t >> 10) & 3;
   
    uint8_t nn = (t >> 6) & 0x1F;
    uint8_t b = (t >> 3) & 7;
    uint8_t d = t & 7;
   
    uint32_t rb = readRegister32(b,g);
    uint32_t rd = readRegister32(d,g);
    switch (op) {
    case 0: {
        //todo
        write32(rb + nn, d, g);
        break;
    }
    case 1: {
        
        writeRegister32(d, rb+nn, g);
        break;
        
    }
    case 2: {
       //todo
        write8(rb + nn, d, g);
        break;

    }
    case 3: {
        nn &= 0x1F;
        
        writeRegister8(d, rb+nn, g);
        
        break;
    }
    }

}
void lsh(uint16_t t,GBA* g) {
    uint8_t op = (t >> 10) & 1;

    uint8_t nn = (t >> 6) & 0x1F;
    uint8_t b = (t >> 3) & 7;
    uint8_t d = t & 7;

    uint32_t rb = readRegister32(b,g);
    uint32_t rd = readRegister32(d,g);
    switch (op) {
    case 0: {
        //todo
        write16(rb + nn, d, g);
        break;
    }
    case 1: {
       
        writeRegister16(d, rb + nn, g);
        break;

    }
  
    }

}
void ldsp(uint16_t t,GBA* g) {
    uint8_t op = (t >> 10) & 1;

    uint8_t nn = t  & 0xFF;
    uint8_t d = (t >> 8) & 7;
   

    uint32_t sp = readRegister32(SP,g);
    uint32_t rd = readRegister32(d,g);
    switch (op) {
    case 0: {
        //todo
        write32(sp + nn, d, g);
        break;
    }
    case 1: {
        
        writeRegister32(d, sp+nn, g);
        break;

    }

    }

}
void gda(uint16_t t,GBA* g) {
    uint8_t op = (t >> 11) & 1;
    uint8_t d = (t >> 8) & 7;
    uint8_t nn = t & 0xFF;
    switch (op){
    case 0: {
        uint32_t pc = readRegister32(PC,g) + 4;
        
        writeRegister32(d, pc + nn, g);
        break;
    }
    case 1: {
        uint32_t sp = readRegister32(SP,g);
        writeRegister32(d, sp + nn, g);
        break;
    }
    default:
        break;
    }

}
void aosp(uint16_t t,GBA* g) {
    uint32_t imm7 = t & 0x7F;
    uint32_t offset = imm7 << 2;
    uint32_t sp = readRegister32(SP,g);
    writeRegister32(SP, sp + offset, g);

}
void ppr(uint16_t t,GBA* g) {
    uint8_t op = (t >> 11) & 1;
    uint8_t lrPc = (t >> 8) & 1;
    uint8_t registersUsed = t & 0xFF;
    switch (op){
    case 0: {
        for (int i = 0; i < 8; i++){
            uint8_t bit = (registersUsed >> 7) & 1;
            if (bit) {
                write32(readRegister32(SP,g), readRegister32(i,g),g);
                writeRegister32(SP, readRegister32(SP, g) - 4,g);
            }
            

        }
        if (lrPc) {
            write32(readRegister32(SP,g), readRegister32(14,g),g);
            writeRegister32(SP, readRegister32(SP, g) - 4, g);
        }
        break;
    }
    case 1: {
        for (int i = 0; i < 8; i++) {
            uint8_t bit = (registersUsed >> 7) & 1;
            if (bit) {
                uint32_t data = read32(readRegister32(SP,g),g);
                
                writeRegister32(i, data,g);
                writeRegister32(SP, readRegister32(SP,g) + 4,g);
            }
        }
        if (lrPc) {
            uint32_t data = read32(readRegister32(SP, g), g);
            
            
            writeRegister32(PC, data, g);
            writeRegister32(SP, readRegister32(PC, g) + 4, g);
        }

        break;
    }
    default:
        break;
    }

}
void mls(uint16_t t,GBA* g) {
    uint8_t op = (t >> 11) & 1;
    uint8_t baseRegister = (t >> 8) & 7;
    uint8_t usedRegisters = t & 0xFF;
    uint32_t baseAdd = readRegister32(baseRegister,g);
    switch (op) {
    case 0: {
        for (int i = 0; i < 8; i++) {
            uint8_t bit = (usedRegisters >> 7) & 1;
            if (bit) {
                write32(baseAdd, readRegister32(i,g),g);
                baseAdd += 4;
            }


        }

        break;
    }
    case 1: {
        for (int i = 0; i < 8; i++) {
            uint8_t bit = (usedRegisters >> 7) & 1;
            if (bit) {
                uint32_t data = read32(baseAdd, g);
                
                writeRegister32(i, data,g);
                baseAdd+=4;
            }
        }
        break;
    }
    }
    writeRegister32(baseRegister, baseAdd,g);

}
void cBranch(uint16_t t,GBA* g) {
    uint8_t op = (t >> 8) & 15;
    uint16_t offset = t & 15;
    int16_t signedOffset = (int8_t)offset;
    if (conditionField(op,g)) {
        
        writeRegister32(PC, readRegister32(PC,g) + (signedOffset << 1), g);
    }

}
void unCBranch(uint16_t t,GBA* g) {
    int16_t signedOffset = (int16_t)(t & 0x7FF);
    writeRegister32(PC, readRegister32(PC, g) + (signedOffset << 1), g);

}
void longBranchL(uint16_t t,GBA* g) {
    uint16_t offset = t & 0x7F;
    int16_t nn = (int16_t)offset;
    writeRegister32(14, readRegister32(PC, g) + (nn << 12), g);
    writeRegister32(PC, readRegister32(14, g) + (nn << 1), g);
    writeRegister32(14, (readRegister32(PC, g)+2)|1, g);
    
 
    
    

}
void sib(uint16_t t,GBA* g) {
    uint8_t op = (t >> 8) & 0xFF;
    uint8_t nn = t & 0xFF;
    uint32_t pc = readRegister32(PC,g)+2;
    uint32_t packedCpsr = packCPSR(g);
    switch (op){
    case 0xDF: {
        updateModeCpsr(1,0,0,1,1,g);
        writeRegister32(14, pc,g);
        g->arm->cpuRegisters.SPSR[0] = packedCpsr;
        writeRegister8(PC, 0x08,g);

        break;
    }
    case 0xBE: {
        //17
        updateModeCpsr(1, 0, 1, 1, 1,g);
        writeRegister32(14, pc+2, g);
        g->arm->cpuRegisters.SPSR[0] = packedCpsr;
        writeRegister8(PC, 0x0C, g);
        break;
    }
    default:
        break;
    }


}
void genCPSR(uint8_t cBits, uint8_t TorA, currentMode mode,GBA* g){
    uint32_t temp = 0;
    temp |= (cBits << 27);
    switch (mode) {
    case USER: {
        temp |= 0x10;
        
        break;
    }
    case FIQ: {
        temp |= 0x11;
        
        break;
    }
    case IRQ: {
        temp |= 0x12;
        
        break;
    }
    case SWI: {
        temp |= 0x13;
        
        break;
    }
    case ABORT: {
        temp |= 0x17;
       
        break;
    }
    case UNDFIND: {
        temp |= 0x1B;
        
        break;
    }
    case SYSTEM: {
        temp |= 0x1F;
        
        break;
    }
    default: {

        break;
    }
    }
    temp |= (TorA << 5);
    loadCPSR(temp,g);
}
void ARM7TDMI::generateRegs(uint8_t reg, uint32_t data, bool ifRandom){
    if (ifRandom){
       
        for (int i = 0; i < 16; i++){
            loadRegisters(0, i);

        }
        for (int i = 0; i < 7; i++) {
            
            loadFIQ(0, i);
        }
        
        for (int i = 0; i < 2; i++) {
            
            loadSVC(0, i);
        }
        for (int i = 0; i < 2; i++) {
            
            loadABT(0, i);
        }
        for (int i = 0; i < 2; i++) {
           
            loadIRQ(0, i);
        }
        for (int i = 0; i < 2; i++) {
           
            loadUND(0, i);
        }

    }

    writeRegister(data, reg);
}


bool initCpu(GBA *g){
    try {
       
        g->arm->wram = new uint8_t[32 * 1024];
        //g->arm->bios = new uint8_t[16 * 1024];
        for (int i = 0; i < 32768; i++){
            
            g->arm->wram[i] = 0;

        }
    }
    catch (const std::bad_alloc& e) {
        std::cerr << "File failed to allocate memory" << "\n";
        return false;
    }
    loadCPSR(0, g);
    for (int i = 0; i < 16; i++){
        g->arm->cpuRegisters.Register[i] = 0;

    }
    for (int i = 0; i < 2; i++){
        g->arm->cpuRegisters.RSVC[i] = 0;
        g->arm->cpuRegisters.RABT[i] = 0;
        g->arm->cpuRegisters.RIRQ[i] = 0;
        g->arm->cpuRegisters.RUND[i] = 0;
        Instructions d;
        d.size.armCode = 0;
        g->arm->pipe.data[i] = d;

       


    }
    for (int i = 0; i < 7; i++){
        g->arm->cpuRegisters.RFIQ[i] = 0;

    }
    for (int i = 0; i < 5; i++){
        g->arm->cpuRegisters.SPSR[i] = 0;
    }
    //Without usine bios
    g->arm->cpuRegisters.Register[PC] = 0x08000000;
    g->arm->pipe.size = 0;
    g->arm->cpuRegisters.Register[SP] = 0x03007F00;

    return true;
}

void runBios(GBA* g){
    if (!loadBios(g)) {
        std::cerr << "Failed to load bios\n";
        return;
    }
    bool ifTrue = true;
        while(ifTrue){
            if (g->arm->instructionCount == 500000){
                ifTrue = false;
                break;
            }
        cycle(g);
        tickTimers(g, g->bus->lastCpuCycles);
        g->bus->lastCpuCycles = 0;
        if (g->arm->workedJump) {
            std::cout << "Jumped correctly\n";
            return;
        }
    }
    std::cerr << "Failed jump\n";
    std::cout << "PC is " << (int)g->arm->cpuRegisters.Register[PC] << '\n';
}

bool freeCpu(ARM7TDMI* a){
    delete[] a->wram;
   //delete[] a->bios;
    return true;
}



uint8_t read8(uint32_t address, GBA *g) {
   
    return busRead8(address,g);
}
uint16_t read16(uint32_t address, GBA* g) {
    if ((address % 2) != 0) {
        address &= ~1;
    }
    return busRead16(address, g);
}
uint32_t read32(uint32_t address, GBA* g) {
    uint32_t rot = (address&3u)*8u;
    if ((address % 4) != 0) {
        address &= ~3;
    }
    uint32_t data = busRead32(address, g);
    
    if (rot) data = (data >> rot) | (data << (32u - rot));

    return data;
}
void write8(uint32_t address, uint8_t data, GBA* g) {
    busWrite8(address, data, g);
}
void write16(uint32_t address, uint16_t data, GBA* g) {
    if ((address % 2) != 0) {
        address &= ~1;
    }
    busWrite16(address, data, g);
}
void write32(uint32_t address, uint32_t data, GBA* g) {
    if ((address % 4) != 0) {
        address &= ~3;
    }
    busWrite32(address, data, g);
}
void writePC(GBA* g, uint32_t data) {
    g->arm->pipe.size = 0;
    g->arm->refill = true;
    g->arm->cpuRegisters.Register[PC] = data;
}
uint32_t readRegister32(uint8_t r, GBA* g){
    switch (g->arm->cpuRegisters.cMode) {
    case SYSTEM: {
        return g->arm->cpuRegisters.Register[r];


    }
    case FIQ: {
        if (r >= 8 && r <= 14) {
            return g->arm->cpuRegisters.RFIQ[r - 8];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }

    }
    case ABORT: {
        if (r >= 13 && r <= 14) {
            return g->arm->cpuRegisters.RABT[r - 13];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }

    }
    case SWI: {
        if (r >= 13 && r <= 14) {
            return g->arm->cpuRegisters.RSVC[r - 13];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }
    }
    case IRQ: {
        if (r >= 13 && r <= 14) {
            return g->arm->cpuRegisters.RIRQ[r - 13];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }
    }
    case UNDFIND: {
        if (r >= 13 && r <= 14) {
            return g->arm->cpuRegisters.RUND[r - 13];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }
    }
    default: {
        return g->arm->cpuRegisters.Register[r];

    }
    }
    return 0;
}
uint16_t readRegister16(uint8_t r, GBA* g){
    switch (g->arm->cpuRegisters.cMode) {
    case SYSTEM: {
        return g->arm->cpuRegisters.Register[r];


    }
    case FIQ: {
        if (r >= 8 && r <= 14) {
            return g->arm->cpuRegisters.RFIQ[r - 8];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }

    }
    case ABORT: {
        if (r >= 13 && r <= 14) {
            return g->arm->cpuRegisters.RABT[r - 13];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }

    }
    case SWI: {
        if (r >= 13 && r <= 14) {
            return g->arm->cpuRegisters.RSVC[r - 13];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }
    }
    case IRQ: {
        if (r >= 13 && r <= 14) {
            return g->arm->cpuRegisters.RIRQ[r - 13];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }
    }
    case UNDFIND: {
        if (r >= 13 && r <= 14) {
            return g->arm->cpuRegisters.RUND[r - 13];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }
    }
    default: {
        return g->arm->cpuRegisters.Register[r];

    }
    }
    return 0;
}
uint8_t readRegister8(uint8_t r, GBA* g) {
    switch (g->arm->cpuRegisters.cMode) {
    case SYSTEM: {
        return g->arm->cpuRegisters.Register[r];


    }
    case FIQ: {
        if (r >= 8 && r <= 14) {
            return g->arm->cpuRegisters.RFIQ[r - 8];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }

    }
    case ABORT: {
        if (r >= 13 && r <= 14) {
            return g->arm->cpuRegisters.RABT[r - 13];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }

    }
    case SWI: {
        if (r >= 13 && r <= 14) {
            return g->arm->cpuRegisters.RSVC[r - 13];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }
    }
    case IRQ: {
        if (r >= 13 && r <= 14) {
            return g->arm->cpuRegisters.RIRQ[r - 13];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }
    }
    case UNDFIND: {
        if (r >= 13 && r <= 14) {
            return g->arm->cpuRegisters.RUND[r - 13];
        }
        else {
            return g->arm->cpuRegisters.Register[r];
        }
    }
    default: {
        return g->arm->cpuRegisters.Register[r];

    }
    }
    return 0;
}

void writeRegister32(uint8_t r, uint32_t data, GBA* g) {
    if (r == 12 && (data == 2 || data == 3)) {
        g->isRunning = false;
        std::cout << "End of test: " << int(data) << std::endl;
    }
    if (r == 15) {
        writePC(g, data);
        return;
    }
    switch (g->arm->cpuRegisters.cMode) {
    case SYSTEM: {
        if (r == 0) {
            int hey = 0;
        }
        g->arm->cpuRegisters.Register[r] = data;
        break;
    }
    case FIQ: {
        if (r >= 8 && r <= 14) {
            g->arm->cpuRegisters.RFIQ[r - 8] = data;
            break;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
            break;
        }

    }
    case ABORT: {
        if (r >= 13 && r <= 14) {
            g->arm->cpuRegisters.RABT[r - 13] = data;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
        }
        break;
    }
    case SWI: {
        if (r >= 13 && r <= 14) {
            g->arm->cpuRegisters.RSVC[r - 13] = data;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
        }
        break;
    }
    case IRQ: {
        if (r >= 13 && r <= 14) {
            g->arm->cpuRegisters.RIRQ[r - 13] = data;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
        }

        break;
    }
    case UNDFIND: {
        if (r >= 13 && r <= 14) {
            g->arm->cpuRegisters.RUND[r - 13] = data;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
        }

        break;
    }
    default: {
        g->arm->cpuRegisters.Register[r] = data;
        break;

    }
    }

}
void writeRegister16(uint8_t r, uint16_t data, GBA* g) {
    if (r == 12 && (data == 2 || data == 3)) {
        g->isRunning = false;
        std::cout << "End of test: " << int(data) << std::endl;
    }
    if (r == 15) {
        writePC(g, data);
        return;
    }
    switch (g->arm->cpuRegisters.cMode) {
    case SYSTEM: {
        if (r == 0) {
            int hey = 0;
        }
        g->arm->cpuRegisters.Register[r] = data;
        break;
    }
    case FIQ: {
        if (r >= 8 && r <= 14) {
            g->arm->cpuRegisters.RFIQ[r - 8] = data;
            break;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
            break;
        }

    }
    case ABORT: {
        if (r >= 13 && r <= 14) {
            g->arm->cpuRegisters.RABT[r - 13] = data;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
        }
        break;
    }
    case SWI: {
        if (r >= 13 && r <= 14) {
            g->arm->cpuRegisters.RSVC[r - 13] = data;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
        }
        break;
    }
    case IRQ: {
        if (r >= 13 && r <= 14) {
            g->arm->cpuRegisters.RIRQ[r - 13] = data;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
        }

        break;
    }
    case UNDFIND: {
        if (r >= 13 && r <= 14) {
            g->arm->cpuRegisters.RUND[r - 13] = data;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
        }

        break;
    }
    default: {
        g->arm->cpuRegisters.Register[r] = data;
        break;

    }
    }
}
void writeRegister8(uint8_t r, uint8_t data, GBA* g) {
    if (r == 12 && (data == 2 || data == 3)) {
        g->isRunning = false;
        std::cout << "End of test: " << int(data) << std::endl;
    }
    if (r == 15) {
        writePC(g, data);
        return;
    }
    switch (g->arm->cpuRegisters.cMode) {
    case SYSTEM: {
        if (r == 0) {
            int hey = 0;
        }
        g->arm->cpuRegisters.Register[r] = data;
        break;
    }
    case FIQ: {
        if (r >= 8 && r <= 14) {
            g->arm->cpuRegisters.RFIQ[r - 8] = data;
            break;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
            break;
        }

    }
    case ABORT: {
        if (r >= 13 && r <= 14) {
            g->arm->cpuRegisters.RABT[r - 13] = data;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
        }
        break;
    }
    case SWI: {
        if (r >= 13 && r <= 14) {
            g->arm->cpuRegisters.RSVC[r - 13] = data;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
        }
        break;
    }
    case IRQ: {
        if (r >= 13 && r <= 14) {
            g->arm->cpuRegisters.RIRQ[r - 13] = data;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
        }

        break;
    }
    case UNDFIND: {
        if (r >= 13 && r <= 14) {
            g->arm->cpuRegisters.RUND[r - 13] = data;
        }
        else {
            g->arm->cpuRegisters.Register[r] = data;
        }

        break;
    }
    default: {
        g->arm->cpuRegisters.Register[r] = data;
        break;

    }
    }
}
void execute32(uint32_t data, GBA* g) {
    uint8_t decoded = decodeArm(data);
    switch (decoded)
    {
    case 0: {
        Multiply(data,g);
        return;
    }
    case 1: {
        bbl(data, g);
        return;
    }
    case 2: {
        bbe(data, g);
        return;
    }
    case 3: {
        blockTransfer(data, g);
        return;
    }
    case 4: {
        swe(data, g);
        return;
    }
    case 5: {
        undefied(data);
        return;
    }
    case 6: {
        singleDTransfer(data, g);
        return;
    }
    case 7: {
        SWP(data, g);
        return;
    }
    case 8: {
        halfTransfer(data, g);
        return;
    }
    case 9: {
        pcrTransfer(data, g);
        return;
    }
    case 0xA: {
        armALU(data, g);
        return;
    }
    default:
        break;
    }
}
void execute16(uint16_t data, GBA* g) {
    uint16_t masked = thumbDecoder(data);
    switch (masked) {
    case 0xDF00: {
        //Software Interrupt
        sib(data, g);
        return;
    }
    case 0xE000: {
        //Unconditional branh
        unCBranch(data, g);
        return;
    }
    case 0xD000: {
        //Conditional Branch
        cBranch(data, g);
        return;
    }
    case 0xC000: {
        //Multiple Load / Store
        mls(data, g);
        return;
    }
    case 0xF000: {
        //Long Branch with Link
        longBranchL(data, g);
        return;
    }
    case 0xB000: {
        //Add Offset to Stack Pointer
        aosp(data, g);
        return;
    }
    case 0xB400: {
        // Push / Pop Registers
        ppr(data, g);
        return;
    }
    case 0x8000: {
        //Load / Store Halfword
        lsh(data, g);
        return;
    }
    case 0x9000: {
        //SP Relative Load / Store
        ldsp(data, g);
        return;
    }
    case 0xA000: {
        //Load Address
        gda(data, g);
        return;
    }
    case 0x6000: {
        // Load / Store with Immediate Offset
        lsio(data, g);
        return;
    }
    case 0x5000: {
        //Load / Store with Register Offset
        lsro(data, g);

        return;
    }
    case 0x5200: {
        //Load / Store Sign-Extended Byte / Halfword
        lshalfword(data, g);
        return;
    }
    case 0x4800: {
        //PC Relative Load
        lpc(data, g);
        return;
    }
    case 0x4400: {
        //Hi Register Operations / Branch Exchange
        hrbe(data, g);
        return;
    }
    case 0x4000: {
        //ALU Operations
        alu(data, g);
        return;
    }
    case 0x2000: {
        //Move / Compare / Add / Subtract Immediate
        mcasi(data, g);
        return;
    }
    case 0x1800: {
        //Add / Subtract
        addSub(data, g);
        return;
    }
    case 0: {
        //Move Shifted Register
        msr(data, g);
        return;
    }
    default:
        break;
    }
}

int calcM(uint32_t rs,bool signedMul) {
    uint32_t top = rs >> 24;  // bits 31-24

    if (signedMul) {
        // Signed case: top 24 bits all zero or all one?
        int32_t srs = (int32_t)rs;

        if ((srs >> 8) == 0 || (srs >> 8) == -1)
            return 1;
        if ((srs >> 16) == 0 || (srs >> 16) == -1)
            return 2;
        if ((srs >> 24) == 0 || (srs >> 24) == -1)
            return 3;
        return 4;
    }
    else {
        // Unsigned case
        if ((rs >> 8) == 0)  return 1;
        if ((rs >> 16) == 0) return 2;
        if ((rs >> 24) == 0) return 3;
        return 4;
    }
}




