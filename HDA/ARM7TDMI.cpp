#include "ARM7TDMI.h"
#include <fstream>
#include <iostream>
#include <cstdlib> // For rand() and srand()
#include <ctime>
#include "HDA.h"
#include "Bus.h"


static constexpr uint8_t LR = 14;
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
    if (g->arm->cpuRegisters.Register[PC] == 0x0300006C) {
        int ehy = 0;
    }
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
    if ((o & 0xFC00) == 0x4000) return 0x4000;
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
    
    if (op == 0) return MUL(S, Destination, n, s, m, g);
    if (op == 1) return MLA(S, Destination, n, s, m, g);
    if (op < 4 || op > 7) return;

    // Long multiplies use RdHi:RdLo as a single 64-bit accumulator.
    uint32_t rm = readRegister32(m, g);
    uint32_t rs = readRegister32(s, g);
    if (op == 4) {
        int cycles = calcM(rs, false) + 1;
        g->bus->totalCycles += cycles;
        g->bus->lastCpuCycles += cycles;
    }
    uint64_t result = (op & 2)
        ? uint64_t(int64_t(int32_t(rm)) * int32_t(rs))
        : uint64_t(rm) * rs;
    if (op & 1) {
        result += (uint64_t(readRegister32(Destination, g)) << 32) | readRegister32(n, g);
    }
    if (S) {
        g->arm->cpsr.N = result >> 63;
        g->arm->cpsr.Z = result == 0;
        g->arm->cpsr.C = 0;
    }
    writeRegister32(n, uint32_t(result), g);
    writeRegister32(Destination, uint32_t(result >> 32), g);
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
        g->arm->cpsr.C = 0;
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
void bbl(uint32_t o, GBA* g) {
    if (!conditionField(o, g)) return;
    uint32_t pc = readRegister32(PC, g);
    uint32_t offset = (o & 0x00FFFFFFu) << 2;
    if (offset & 0x02000000u) offset |= 0xFC000000u;
    if (o & (1u << 24)) writeRegister32(LR, pc - 4, g);
    writePC(g, pc + offset);
}
bool isBBE(uint32_t o){
    const uint32_t formatMask = 0x12FFF10;
    const uint32_t BBEFormat = 0xFFFFFF0;
    uint32_t masked = o & BBEFormat;
    return masked == formatMask;
}
static void branchExchange(uint32_t target, GBA* g) {
    g->arm->cpsr.T = target & 1;
    writePC(g, target);
}

void bbe(uint32_t o, GBA* g) {
    if (conditionField(o, g)) branchExchange(readRegister32(o & 15, g), g);
}
bool isBlockTransfer(uint32_t o){
    const uint32_t formatMask = 0xE000000;
    uint32_t masked = o & formatMask;
    return masked == 0x8000000;
}
static inline uint32_t readUserRegister32(uint8_t r, GBA* g) {
    if (r == PC) return readRegister32(r, g);
    return g->arm->cpuRegisters.Register[r];
}

static inline void writeUserRegister32(uint8_t r, uint32_t data, GBA* g) {
    if (r == PC) {
        writeRegister32(r, data, g);
        return;
    }
    g->arm->cpuRegisters.Register[r] = data;
}

void blockTransfer(uint32_t o, GBA* g) {
    if (!conditionField(o, g))return;
    bool P = (o >> 24) & 1;
    bool U = (o >> 23) & 1;
    bool S = (o >> 22) & 1;
    bool W = (o >> 21) & 1;
    bool L = (o >> 20) & 1;

    uint8_t Rn = (o >> 16) & 0xF;
    uint16_t regList = o & 0xFFFF;
    bool userBankTransfer = S && (!L || (regList & (1 << PC)) == 0);
    uint32_t regCount = 0;
    for (int r = 0; r < 16; r++) {
        if (regList & (1 << r)) {
            regCount++;
        }
    }

    uint32_t base = readRegister32(Rn, g);

    uint32_t startAddr;
    if (U) {
        startAddr = P ? (base + 4) : base;
    }
    else {
        startAddr = P ? (base -  4 * regCount) : (base -  4 * regCount + 4);
    }

    uint32_t addr = startAddr;
    bool writeBack = W && !(L && (regList & (1u << Rn)));
    uint32_t finalBase = U ? base + 4 * regCount : base - 4 * regCount;
    for (int r = 0; r < 16; r++) {
        if (regList & (1 << r)) {
            if (!L) {
                uint32_t val = userBankTransfer ? readUserRegister32(r, g) : readRegister32(r, g);
                write32(addr, r == PC ? val + 4 : val, g);
            }
            else {
                uint32_t val = read32(addr, g);
                if (r == 15) {
                    // Write back to the original bank before restoring CPSR.
                    if (writeBack) writeRegister32(Rn, finalBase, g);
                    if (S) {
                        loadCPSR(readSPSR(0, g), g);
                    }
                    writeRegister32(PC, val, g);
                    return;
                }
                else {
                    if (userBankTransfer) writeUserRegister32(r, val, g);
                    else writeRegister32(r, val, g);
                }
            }
            addr += 4;
        }
    }

    if (writeBack) writeRegister32(Rn, finalBase, g);
}

static void softwareInterrupt(GBA* g) {
    uint32_t next = readRegister32(PC, g) - (g->arm->cpsr.T ? 2 : 4);
    uint32_t saved = packCPSR(g);
    updateModeCpsr(1, 0, 0, 1, 1, g);
    writeRegister32(LR, next, g);
    writeSPSR(saved, 0, g);
    g->arm->cpsr.T = 0;
    g->arm->cpsr.I = 1;
    writePC(g, 0x08);
}

void swe(uint32_t o, GBA* g) {
    if (conditionField(o, g)) softwareInterrupt(g);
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
void singleDTransfer(uint32_t o, GBA* g) {
    if (!conditionField(o, g))
        return;
    bool I = (o >> 25) & 1;
    bool P = (o >> 24) & 1;
    bool U = (o >> 23) & 1;
    bool B = (o >> 22) & 1;
    bool W = (o >> 21) & 1;
    bool L = (o >> 20) & 1;

    uint8_t Rn = (o >> 16) & 0xF;
    uint8_t Rd = (o >> 12) & 0xF;

    uint32_t offset;
    if (!I) {
        offset = o & 0xFFF; // 12 bit immediate
    }
    else {
        uint8_t shiftType = (o >> 5) & 3;
        uint8_t shiftAmount = (o >> 7) & 0x1F;
        uint8_t Rm = o & 0xF;
        uint32_t value = readRegister32(Rm, g);
        switch (shiftType) {
        case 0: offset = value << shiftAmount; break;   // LSL
        case 1: offset = (shiftAmount == 0) ? 0 : (value >> shiftAmount); break;   // LSR
        case 2: offset = (shiftAmount == 0) ? ((value & 0x80000000) ? 0xFFFFFFFF : 0) : static_cast<uint32_t>(static_cast<int32_t>(value) >> shiftAmount); break; // ASR
        case 3: offset = (shiftAmount == 0) ? ((g->arm->cpsr.C << 31) | (value >> 1)) : ror(value, shiftAmount); break; // ROR
        }
    }

    uint32_t base = readRegister32(Rn, g);
    uint32_t address;

    if (P) {
        address = U ? (base + offset) : (base -  offset);
        if (W) writeRegister32(Rn, address, g);
    }
    else {
        address = base;
        uint32_t newBase = U ? (base + offset) : (base  - offset);
        writeRegister32(Rn, newBase, g); // writeback always
    }

    if (L) {
        if (B) {

            uint8_t data = read8(address, g);
            writeRegister32(Rd, static_cast<uint32_t>(data), g);
        }
        else {

            uint32_t data = read32(address, g);
            writeRegister32(Rd, data, g);
        }
    }
    else {
        if (B) {
            write8(address, readRegister8(Rd, g), g);
        }
        else {
            uint32_t storeValue = readRegister32(Rd, g);
            if (Rd == PC) {
                storeValue += 4u;
            }
            write32(address, storeValue, g);
        }
    }
}
struct ArmShifterResult {
    uint32_t value;
    uint8_t carry;
};

static inline void armSetNZ(GBA* g, uint32_t result) {
    g->arm->cpsr.N = (result >> 31) & 1;
    g->arm->cpsr.Z = (result == 0);
}

static inline void armSetAddFlags(GBA* g, uint32_t lhs, uint32_t rhs, uint32_t result) {
    armSetNZ(g, result);
    g->arm->cpsr.C = result < lhs;
    g->arm->cpsr.V = ((~(lhs ^ rhs) & (lhs ^ result)) >> 31) & 1;
}

static inline void armSetSubFlags(GBA* g, uint32_t lhs, uint32_t rhs, uint32_t result) {
    armSetNZ(g, result);
    g->arm->cpsr.C = lhs >= rhs;
    g->arm->cpsr.V = (((lhs ^ rhs) & (lhs ^ result)) >> 31) & 1;
}

static inline ArmShifterResult armDecodeOperand2(uint32_t o, GBA* g) {
    ArmShifterResult out;
    out.value = 0;
    out.carry = g->arm->cpsr.C;

    uint8_t I = (o >> 25) & 1;
    if (I) {
        uint8_t rotate = ((o >> 8) & 0xF) * 2;
        uint32_t imm8 = o & 0xFF;
        out.value = ror(imm8, rotate);
        if (rotate != 0) {
            out.carry = (out.value >> 31) & 1;
        }
        return out;
    }

    uint8_t Rm = o & 0xF;
    uint32_t value = readRegister32(Rm, g);
    uint8_t R = (o >> 4) & 1;
    uint8_t shiftType = (o >> 5) & 3;

    if (R == 0) {
        uint8_t shiftAmount = (o >> 7) & 0x1F;
        switch (shiftType) {
        case 0:
            out.value = value << shiftAmount;
            if (shiftAmount != 0) out.carry = (value >> (32 - shiftAmount)) & 1;
            break;
        case 1:
            if (shiftAmount == 0) {
                out.value = 0;
                out.carry = (value >> 31) & 1;
            }
            else {
                out.value = value >> shiftAmount;
                out.carry = (value >> (shiftAmount - 1)) & 1;
            }
            break;
        case 2:
            if (shiftAmount == 0) {
                out.value = (value & 0x80000000) ? 0xFFFFFFFF : 0;
                out.carry = (value >> 31) & 1;
            }
            else {
                out.value = static_cast<uint32_t>(static_cast<int32_t>(value) >> shiftAmount);
                out.carry = (value >> (shiftAmount - 1)) & 1;
            }
            break;
        case 3:
            if (shiftAmount == 0) {
                out.value = (g->arm->cpsr.C << 31) | (value >> 1);
                out.carry = value & 1;
            }
            else {
                out.value = ror(value, shiftAmount);
                out.carry = (out.value >> 31) & 1;
            }
            break;
        }
        return out;
    }

    uint8_t Rs = (o >> 8) & 0xF;
    uint32_t shiftAmount = readRegister8(Rs, g);
    switch (shiftType) {
    case 0:
        if (shiftAmount == 0) out.value = value;
        else if (shiftAmount < 32) {
            out.value = value << shiftAmount;
            out.carry = (value >> (32 - shiftAmount)) & 1;
        }
        else if (shiftAmount == 32) {
            out.value = 0;
            out.carry = value & 1;
        }
        else {
            out.value = 0;
            out.carry = 0;
        }
        break;
    case 1:
        if (shiftAmount == 0) out.value = value;
        else if (shiftAmount < 32) {
            out.value = value >> shiftAmount;
            out.carry = (value >> (shiftAmount - 1)) & 1;
        }
        else if (shiftAmount == 32) {
            out.value = 0;
            out.carry = (value >> 31) & 1;
        }
        else {
            out.value = 0;
            out.carry = 0;
        }
        break;
    case 2:
        if (shiftAmount == 0) out.value = value;
        else if (shiftAmount < 32) {
            out.value = static_cast<uint32_t>(static_cast<int32_t>(value) >> shiftAmount);
            out.carry = (value >> (shiftAmount - 1)) & 1;
        }
        else {
            out.value = (value & 0x80000000) ? 0xFFFFFFFF : 0;
            out.carry = (value >> 31) & 1;
        }
        break;
    case 3:
        if (shiftAmount == 0) {
            out.value = value;
        }
        else {
            uint8_t amount = shiftAmount & 31;
            if (amount == 0) {
                out.value = value;
                out.carry = (value >> 31) & 1;
            }
            else {
                out.value = ror(value, amount);
                out.carry = (out.value >> 31) & 1;
            }
        }
        break;
    }
    return out;
}

static inline void armWriteDataResult(uint8_t d, uint32_t result, uint8_t S, GBA* g) {
    if (S && d == PC) {
        uint32_t temp = readSPSR(0, g);
        loadCPSR(temp, g);
    }
    writeRegister32(d, result, g);
}

void armALU(uint32_t o, GBA* g) {
    if (!conditionField(o, g))return;
    uint8_t op = (o >> 21) & 15;
    uint8_t S = (o >> 20) & 1;
    uint8_t n = (o >> 16) & 15;
    uint8_t d = (o >> 12) & 15;
    uint32_t originalValue = readRegister32(n, g);
    uint8_t carryBefore = g->arm->cpsr.C;
    ArmShifterResult shifter = armDecodeOperand2(o, g);
    uint32_t Operand2 = shifter.value;
    switch (op) {
    case 0: {
        uint32_t results = originalValue & Operand2;
        if (S) {
            armSetNZ(g, results);
            g->arm->cpsr.C = shifter.carry;

        }
        armWriteDataResult(d, results, S, g);
        break;
    }
    case 1: {
        uint32_t results = originalValue ^ Operand2;
        if (S) {
            armSetNZ(g, results);
            g->arm->cpsr.C = shifter.carry;
        }
        armWriteDataResult(d, results, S, g);
        break;
    }
    case 2: {

        uint32_t result = originalValue -  Operand2;

        if (S) {
            armSetSubFlags(g, originalValue, Operand2, result);

        }
        armWriteDataResult(d, result, S, g);
        break;
    }
    case 3: {
        uint32_t result = Operand2 -  originalValue;

        if (S) {
            armSetSubFlags(g, Operand2, originalValue, result);
        }
        armWriteDataResult(d, result, S, g);
        break;
    }
    case 4: {
        uint32_t result = originalValue + Operand2;

        if (S){
            armSetAddFlags(g, originalValue, Operand2, result);
        }
        armWriteDataResult(d, result, S, g);
        break;
    }
    case 5: {
        uint64_t wide = (uint64_t)originalValue + (uint64_t)Operand2 + (uint64_t)carryBefore;
        uint32_t results = originalValue + Operand2 + carryBefore;
        if (S) {
            armSetNZ(g, results);
            g->arm->cpsr.C = (wide >> 32) & 1;
            g->arm->cpsr.V = ((~(originalValue ^ Operand2) & (originalValue ^ results)) >> 31) & 1;
        }
        armWriteDataResult(d, results, S, g);
        break;
    }
    case 6: {

        uint32_t borrow = carryBefore ? 0 : 1;
        uint32_t rhs = Operand2 + borrow;
        uint32_t results = originalValue - rhs;
        if (S){
            armSetNZ(g, results);
            g->arm->cpsr.C = static_cast<uint64_t>(originalValue) >= static_cast<uint64_t>(Operand2) + borrow;
            g->arm->cpsr.V = (((originalValue ^ Operand2) & (originalValue ^ results)) >> 31) & 1;
        }
        armWriteDataResult(d, results, S, g);
        break;
    }
    case 7: {
        uint32_t borrow = carryBefore ? 0 : 1;
        uint32_t rhs = originalValue + borrow;
        uint32_t results = Operand2 - rhs;
        if (S) {
            armSetNZ(g, results);
            g->arm->cpsr.C = static_cast<uint64_t>(Operand2) >= static_cast<uint64_t>(originalValue) + borrow;
            g->arm->cpsr.V = (((Operand2 ^ originalValue) & (Operand2 ^ results)) >> 31) & 1;
        }
        armWriteDataResult(d, results, S, g);
        break;
    }
    case 8: {
        uint32_t results = originalValue & Operand2;
        armSetNZ(g, results);
        g->arm->cpsr.C = shifter.carry;
        break;
    }
    case 9: {
        uint32_t results = originalValue ^ Operand2;
        armSetNZ(g, results);
        g->arm->cpsr.C = shifter.carry;

        break;
    }
    case 0xA: {
        uint32_t results = originalValue  - Operand2;
        armSetSubFlags(g, originalValue, Operand2, results);
        break;
    }
    case 0xB: {
        uint32_t results = originalValue + Operand2;
        armSetAddFlags(g, originalValue, Operand2, results);
        break;
    }
    case 0xC: {
        uint32_t results = originalValue | Operand2;
        if (S) {
            armSetNZ(g, results);
            g->arm->cpsr.C = shifter.carry;
        }
        armWriteDataResult(d, results, S, g);
        break;
    }
    case 0xD: {

        if (S)
        {
            armSetNZ(g, Operand2);
            g->arm->cpsr.C = shifter.carry;
        }

        armWriteDataResult(d, Operand2, S, g);
        break;
    }
    case 0xE: {
        uint32_t results = originalValue & ~Operand2;
        if (S) {

            armSetNZ(g, results);
            g->arm->cpsr.C = shifter.carry;
        }
        armWriteDataResult(d, results, S, g);
        break;
    }
    case 0xF: {
        uint32_t results = ~Operand2;
        if (S)
        {
            armSetNZ(g, results);
            g->arm->cpsr.C = shifter.carry;
        }
        armWriteDataResult(d, results, S, g);
        break;
    }
    default:
        break;
    }

}
void pcrTransfer(uint32_t o, GBA* g) {
    if (!conditionField(o, g))return;
    uint8_t I = (o >> 25) & 1;
    uint8_t psr = (o >> 22) & 1;
    uint8_t op = (o >> 21) & 1;
    switch (op) {
    case 0: {
        uint8_t d = (o >> 12) & 15;
        if (psr) {
            if (g->arm->cpuRegisters.cMode == USER || g->arm->cpuRegisters.cMode == SYSTEM)return;
            uint32_t data = readSPSR(8, g);
            writeRegister32(d, data, g);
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
            uint8_t shiftAmount = (o >> 8) & 15;
            shiftAmount *= 2;
            nn = ror(imm, shiftAmount);

        }
        else {
            uint8_t temp = o & 15;
            nn = readRegister32(temp, g);
        }
        uint32_t mask = 0;
        if (c) mask |= 0x000000FF;
        if (x) mask |= 0x0000FF00;
        if (s) mask |= 0x00FF0000;
        if (f) mask |= 0xFF000000;

        if (psr) {
            if (g->arm->cpuRegisters.cMode == USER || g->arm->cpuRegisters.cMode == SYSTEM)return;
            uint32_t data = readSPSR(8, g);
            data = (data & ~mask) | (nn & mask);
            writeSPSR(data, 8, g);
        }
        else {
            if (g->arm->cpuRegisters.cMode == USER) {
                mask &= 0xFF000000;
            }
            uint32_t data = packCPSR(g);
            data = (data & ~mask) | (nn & mask);
            loadCPSR(data, g);
        }

        break;
    }
    default:
        break;
    }
}
void halfTransfer(uint32_t instr,GBA* g)
{
    if (!conditionField(instr, g)) return;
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
            writeRegister32(Rd, val, g);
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
void SWP(uint32_t instr, GBA* g) {
    if (!conditionField(instr, g))
        return;
    uint8_t b = (instr >> 22) & 1;
    uint8_t n = (instr >> 16) & 0xF;
    uint8_t d = (instr >> 12) & 0xF;
    uint8_t m = instr & 0xF;
    uint32_t address = readRegister32(n, g);
    uint32_t rm = readRegister32(m, g);
    if (b) {
        uint8_t data = read8(address, g);
        write8(address, static_cast<uint8_t>(rm), g);
        writeRegister32(d, data, g);
    }
    else {
        uint32_t data = read32(address, g);
        write32(address, rm, g);
        writeRegister32(d, data, g);
    }
}
inline uint32_t ror(uint32_t shift, uint32_t amount) {
    amount &= 31;
    if (amount == 0) return shift;
    return (shift >> amount) | (shift << (32 -  amount));

}
static inline int32_t thumbSignExtend(uint32_t value, int bits) {
    uint32_t signBit = 1u << (bits - 1);
    uint32_t mask = (1u << bits) - 1;
    value &= mask;
    return static_cast<int32_t>((value ^ signBit) - signBit);
}
void msr(uint16_t t, GBA* g) {
    uint8_t op = (t >> 11) & 3;
    uint8_t offset = (t >> 6) & 0x1f;
    uint8_t s = (t >> 3) & 7;
    uint8_t d = t & 7;
    switch (op) {
    case 0: {
        uint32_t data = readRegister32(s, g);
        uint32_t result = data << offset;
        if (offset != 0) {
            g->arm->cpsr.C = (data >> (32 - offset)) & 1;
        }
        armSetNZ(g, result);
        writeRegister32(d, result, g);

        break;
    }
    case 1: {
        uint32_t data = readRegister32(s, g);
        uint32_t result;

        if (offset == 0)
        {
            g->arm->cpsr.C = data >> 31;
            result = 0;
        }
        else
        {
            g->arm->cpsr.C = (data >> (offset - 1)) & 1;
            result = data >> offset;
        }
        armSetNZ(g, result);
        writeRegister32(d, result, g);
        break;
    }
    case 2: {
        uint32_t value = readRegister32(s, g);
        uint32_t result;

        if (offset == 0)
        {
            g->arm->cpsr.C = value >> 31;

            if (value & 0x80000000)
                result = 0xFFFFFFFF;
            else
                result = 0;
        }
        else
        {
            g->arm->cpsr.C = (value >> (offset - 1)) & 1;
            result = (uint32_t)((int32_t)value >> offset);
        }

        armSetNZ(g, result);
        writeRegister32(d, result, g);
        break;
    }

    }

}
void addSub(uint16_t t, GBA* g) {
    uint8_t op = (t >> 9) & 3;
    uint8_t n = (t >> 6) & 7;
    uint8_t s = (t >> 3) & 7;
    uint8_t d = t & 7;
    uint32_t originalValue = readRegister32(s, g);
    switch (op)
    {
    case 0: {
        uint32_t lhs = originalValue;
        uint32_t rhs = readRegister32(n, g);
        uint32_t result = lhs + rhs;
        armSetAddFlags(g, lhs, rhs, result);
        writeRegister32(d, result, g);
        break;
    }
    case 1: {
        uint32_t lhs = originalValue;
        uint32_t rhs = readRegister32(n, g);
        uint32_t results = lhs - rhs;
        armSetSubFlags(g, lhs, rhs, results);
        writeRegister32(d, results, g);
        break;
    }
    case 2: {
        uint32_t lhs = originalValue;
        uint32_t rhs = n;
        uint32_t results = lhs + rhs;
        armSetAddFlags(g, lhs, rhs, results);
        writeRegister32(d, results, g);

        break;
    }
    case 3: {
        uint32_t lhs = originalValue;
        uint32_t rhs = n;
        uint32_t results = lhs - rhs;
        armSetSubFlags(g, lhs, rhs, results);
        writeRegister32(d, results, g);
        break;
    }
    default:
        break;
    }

}
void mcasi(uint16_t t, GBA* g) {
    uint8_t op = (t >> 11) & 3;
    uint8_t d = (t >> 8) & 7;
    uint8_t n = t & 0xFF;
    uint32_t originalValue = readRegister32(d, g);
    switch (op) {
    case 0: {
        armSetNZ(g, n);
        writeRegister32(d, n, g);

        break;
    }
    case 1: {
        uint32_t results = originalValue -  n;
        armSetSubFlags(g, originalValue, n, results);
        break;
    }
    case 2: {

        uint32_t results = originalValue + n;
        armSetAddFlags(g, originalValue, n, results);
        writeRegister32(d, results, g);

        break;
    }
    case 3: {

        uint32_t results = originalValue  - n;
        armSetSubFlags(g, originalValue, n, results);
        writeRegister32(d, results, g);
        break;
    }
    default:
        break;
    }
}
void alu(uint16_t t, GBA* g) {
    uint8_t op = (t >> 6) & 15;
    uint8_t s = (t >> 3) & 7;
    uint8_t d = t & 7;
    uint32_t originalValue = readRegister32(d, g);
    switch (op) {
    case 0: {
        uint32_t results = originalValue & readRegister32(s, g);
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        writeRegister32(d, results, g);
        break;
    }
    case 1: {
        uint32_t results = originalValue ^ readRegister32(s, g);
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        writeRegister32(d, results, g);
        break;
    }
    case 2: {
        uint8_t offset = readRegister8(s, g);
        uint32_t result = originalValue;
        if (offset < 32) {
            if (offset != 0) {
                g->arm->cpsr.C = (originalValue >> (32 - offset)) & 1;
                result = originalValue << offset;
            }
        }
        else if (offset == 32) {
            g->arm->cpsr.C = originalValue & 1;
            result = 0;
        }
        else {
            g->arm->cpsr.C = 0;
            result = 0;
        }
        armSetNZ(g, result);
        writeRegister32(d, result, g);
        break;
    }
    case 3: {
        uint8_t offset = readRegister8(s, g);
        uint32_t data = readRegister32(d, g);
        uint32_t result = data;
        if (offset < 32) {
            if (offset != 0) {
                g->arm->cpsr.C = (data >> (offset - 1)) & 1;
                result = data >> offset;
            }
        }
        else if (offset == 32) {
            g->arm->cpsr.C = (data >> 31) & 1;
            result = 0;
        }
        else {
            g->arm->cpsr.C = 0;
            result = 0;
        }
        armSetNZ(g, result);
        writeRegister32(d, result, g);
        break;
    }
    case 4: {
        uint8_t offset = readRegister8(s, g);
        uint32_t value = readRegister32(d, g);
        uint32_t result = value;
        if (offset < 32) {
            if (offset != 0) {
                g->arm->cpsr.C = (value >> (offset - 1)) & 1;
                result = static_cast<uint32_t>(static_cast<int32_t>(value) >> offset);
            }
        }
        else {
            g->arm->cpsr.C = (value >> 31) & 1;
            result = (value & 0x80000000) ? 0xFFFFFFFF : 0;
        }
        armSetNZ(g, result);
        writeRegister32(d, result, g);
        break;
    }
    case 5: {
        uint32_t rhs = readRegister32(s, g);
        uint32_t carry = g->arm->cpsr.C ? 1 : 0;
        uint32_t results = originalValue + rhs + carry;
        armSetNZ(g, results);
        g->arm->cpsr.C = (static_cast<uint64_t>(originalValue) + rhs + carry) > 0xFFFFFFFFull;
        g->arm->cpsr.V = ((~(originalValue ^ rhs) & (originalValue ^ results)) >> 31) & 1;
        writeRegister32(d, results, g);
        break;
    }
    case 6: {
        uint32_t rhs = readRegister32(s, g);
        uint32_t borrow = g->arm->cpsr.C ? 0 : 1;
        uint32_t rhsWithBorrow = rhs + borrow;
        uint32_t results = originalValue - rhsWithBorrow;
        armSetNZ(g, results);
        g->arm->cpsr.C = static_cast<uint64_t>(originalValue) >= static_cast<uint64_t>(rhs) + borrow;
        g->arm->cpsr.V = (((originalValue ^ rhs) & (originalValue ^ results)) >> 31) & 1;
        writeRegister32(d, results, g);
        break;
    }
    case 7: {
        uint32_t results = originalValue;
        uint8_t offset = readRegister8(s, g);
        if (offset != 0) {
            uint8_t amount = offset & 31;
            if (amount == 0) {
                g->arm->cpsr.C = (results >> 31) & 1;
            }
            else {
                results = ror(results, amount);
                g->arm->cpsr.C = (results >> 31) & 1;
            }
        }
        armSetNZ(g, results);
        writeRegister32(d, results, g);
        break;
    }
    case 8: {
        uint32_t results = originalValue & readRegister32(s, g);
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        break;
    }
    case 9: {
        uint32_t rhs = readRegister32(s, g);
        uint32_t results = 0  - rhs;
        armSetSubFlags(g, 0, rhs, results);
        writeRegister32(d, results, g);

        break;
    }
    case 0xA: {
        uint32_t rhs = readRegister32(s, g);
        uint32_t results = originalValue  - rhs;
        armSetSubFlags(g, originalValue, rhs, results);
        break;
    }
    case 0xB: {
        uint32_t rhs = readRegister32(s, g);
        uint32_t results = originalValue + rhs;
        armSetAddFlags(g, originalValue, rhs, results);
        break;
    }
    case 0xC: {
        uint32_t results = originalValue | readRegister32(s, g);
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        writeRegister32(d, results, g);
        break;
    }
    case 0xD: {
        uint32_t results = originalValue * readRegister32(s, g);
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        writeRegister32(d, results, g);
        break;
    }
    case 0xE: {
        uint32_t results = originalValue & ~readRegister32(s, g);
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        writeRegister32(d, results, g);
        break;
    }
    case 0xF: {
        uint32_t results = ~readRegister32(s, g);
        g->arm->cpsr.N = (results >> 31) & 1;
        g->arm->cpsr.Z = (results == 0);
        writeRegister32(d, results, g);
        break;
    }
    default:
        break;
    }
}
void hrbe(uint16_t t, GBA* g) {

    uint8_t op = (t >> 8) & 3;
    uint8_t msbd = (t >> 7) & 1;
    uint8_t msbs = (t >> 6) & 1;
    uint8_t s = ((msbs << 3) | ((t >> 3) & 0x7));
    uint8_t d = ((msbd << 3) | (t & 0x7));

    uint32_t rs = readRegister32(s, g);
    uint32_t rd = readRegister32(d, g);

    switch (op) {
    case 0: {
        uint32_t results = rd + rs;

        writeRegister32(d, results, g);
        break;
    }
    case 1: {
        uint32_t results = rd -  rs;
        armSetSubFlags(g, rd, rs, results);
        break;
    }
    case 2: {
        writeRegister32(d, rs, g);
        break;
    }
    case 3: {

        if (!msbd) branchExchange(rs, g);
        break;
    }
    default:
        break;
    }
}
void lpc(uint16_t t, GBA* g) {
    uint8_t d = (t >> 8) & 7;
    uint32_t nn = (t & 0xFF) << 2;
    uint32_t pc = readRegister32(PC, g) & ~2u;
    uint32_t data = read32(pc + nn, g);

    writeRegister32(d, data, g);

}
void lsro(uint16_t t, GBA* g) {
    uint8_t op = (t >> 10) & 3;
    uint8_t o = (t >> 6) & 7;
    uint8_t b = (t >> 3) & 7;
    uint8_t d = t & 7;
    uint32_t ro = readRegister32(o, g);
    uint32_t rb = readRegister32(b, g);
    uint32_t rd = readRegister32(d, g);
    switch (op) {
    case 0: {
        write32(rb + ro, rd, g);
        break;
    }
    case 1: {
        write8(rb + ro, static_cast<uint8_t>(rd), g);
        break;
    }
    case 2: {

        writeRegister32(d, read32(rb + ro, g), g);
        break;
    }
    case 3: {
        writeRegister32(d, read8(rb + ro, g), g);
        break;
    }
    }
}
void lshalfword(uint16_t t, GBA* g) {
    uint8_t op = (t >> 10) & 3;
    uint8_t o = (t >> 6) & 7;
    uint8_t b = (t >> 3) & 7;
    uint8_t d = t & 7;
    uint32_t ro = readRegister32(o, g);
    uint32_t rb = readRegister32(b, g);
    uint32_t rd = readRegister32(d, g);
    switch (op) {
    case 0: {
        write16(rb + ro, static_cast<uint16_t>(rd), g);
        break;
    }
    case 1: {
        uint32_t value = read8(rb + ro, g);
        if ((value >> 7) & 1) {
            value |= 0xFFFFFF00;
        }
        writeRegister32(d, value, g);
        break;
    }
    case 2: {
        writeRegister32(d, read16(rb + ro, g), g);
        break;

    }
    case 3: {
        uint32_t value = read16(rb + ro, g);
        if ((value >> 15) & 1) {
            value |= 0xFFFF0000;
        }
        writeRegister32(d, value, g);
        break;
    }
    }

}
void lsio(uint16_t t, GBA* g) {
    uint8_t op = (t >> 11) & 3;

    uint8_t nn = (t >> 6) & 0x1F;
    uint8_t b = (t >> 3) & 7;
    uint8_t d = t & 7;

    uint32_t rb = readRegister32(b, g);
    uint32_t rd = readRegister32(d, g);
    switch (op) {
    case 0: {
        write32(rb + (nn << 2), rd, g);
        break;
    }
    case 1: {

        writeRegister32(d, read32(rb + (nn << 2), g), g);
        break;

    }
    case 2: {
        write8(rb + nn, static_cast<uint8_t>(rd), g);
        break;

    }
    case 3: {
        writeRegister32(d, read8(rb + nn, g), g);

        break;
    }
    }

}
void lsh(uint16_t t, GBA* g) {
    uint8_t op = (t >> 11) & 1;

    uint8_t nn = (t >> 6) & 0x1F;
    uint8_t b = (t >> 3) & 7;
    uint8_t d = t & 7;

    uint32_t rb = readRegister32(b, g);
    uint32_t rd = readRegister32(d, g);
    switch (op) {
    case 0: {
        write16(rb + (nn << 1), static_cast<uint16_t>(rd), g);
        break;
    }
    case 1: {

        writeRegister32(d, read16(rb + (nn << 1), g), g);
        break;

    }

    }

}
void ldsp(uint16_t t, GBA* g) {
    uint8_t op = (t >> 11) & 1;

    uint8_t nn = t & 0xFF;
    uint8_t d = (t >> 8) & 7;

    uint32_t sp = readRegister32(SP, g);
    uint32_t rd = readRegister32(d, g);
    switch (op) {
    case 0: {
        write32(sp + (nn << 2), rd, g);
        break;
    }
    case 1: {

        writeRegister32(d, read32(sp + (nn << 2), g), g);
        break;

    }

    }

}
void gda(uint16_t t, GBA* g) {
    uint8_t op = (t >> 11) & 1;
    uint8_t d = (t >> 8) & 7;
    uint8_t nn = t & 0xFF;
    switch (op) {
    case 0: {
        uint32_t pc = readRegister32(PC, g) & ~2u;

        writeRegister32(d, pc + (nn << 2), g);
        break;
    }
    case 1: {
        uint32_t sp = readRegister32(SP, g);
        writeRegister32(d, sp + (nn << 2), g);
        break;
    }
    default:
        break;
    }

}
void aosp(uint16_t t, GBA* g) {
    uint32_t imm7 = t & 0x7F;
    uint32_t offset = imm7 << 2;
    uint32_t sp = readRegister32(SP, g);
    if ((t >> 7) & 1) {
        writeRegister32(SP, sp - offset, g);
    }
    else {
        writeRegister32(SP, sp + offset, g);
    }

}
void ppr(uint16_t t, GBA* g) {
    uint8_t op = (t >> 11) & 1;
    uint8_t lrPc = (t >> 8) & 1;
    uint8_t registersUsed = t & 0xFF;
    switch (op) {
    case 0: {
        uint32_t sp = readRegister32(SP, g);
        uint32_t count = lrPc;
        for (int i = 0; i < 8; i++) {
            if ((registersUsed >> i) & 1) {
                count++;
            }
        }

        sp -= count * 4;
        uint32_t address = sp;
        for (int i = 0; i < 8; i++) {
            uint8_t bit = (registersUsed >> i) & 1;
            if (bit) {
                write32(address, readRegister32(i, g), g);
                address += 4;
            }
        }

        if (lrPc) {
            write32(address, readRegister32(14, g), g);
        }
        writeRegister32(SP, sp, g);
        break;
    }
    case 1: {
        uint32_t sp = readRegister32(SP, g);
        for (int i = 0; i < 8; i++) {
            uint8_t bit = (registersUsed >> i) & 1;
            if (bit) {
                uint32_t data = read32(sp, g);

                writeRegister32(i, data, g);
                sp += 4;
            }
        }
        if (lrPc) {
            uint32_t data = read32(sp, g);
            writeRegister32(PC, data, g);
            sp += 4;
        }
        writeRegister32(SP, sp, g);

        break;
    }
    default:
        break;
    }

}
void mls(uint16_t t, GBA* g) {
    uint8_t op = (t >> 11) & 1;
    uint8_t baseRegister = (t >> 8) & 7;
    uint8_t usedRegisters = t & 0xFF;
    bool baseInList = ((usedRegisters >> baseRegister) & 1) != 0;
    uint32_t baseAdd = readRegister32(baseRegister, g);
    switch (op) {
    case 0: {
        for (int i = 0; i < 8; i++) {
            uint8_t bit = (usedRegisters >> i) & 1;
            if (bit) {
                write32(baseAdd, readRegister32(i, g), g);
                baseAdd += 4;
            }

        }

        break;
    }
    case 1: {
        for (int i = 0; i < 8; i++) {
            uint8_t bit = (usedRegisters >> i) & 1;
            if (bit) {
                uint32_t data = read32(baseAdd, g);

                writeRegister32(i, data, g);
                baseAdd += 4;
            }
        }
        break;
    }
    }
    if (op == 0 || !baseInList) {
        writeRegister32(baseRegister, baseAdd, g);
    }

}
void cBranch(uint16_t t, GBA* g) {
    uint8_t op = (t >> 8) & 15;
    int32_t signedOffset = thumbSignExtend(t & 0xFF, 8);
    if (conditionField(uint32_t(op) << 28, g)) {

        writeRegister32(PC, readRegister32(PC, g) + (signedOffset * 2), g);
    }

}
void unCBranch(uint16_t t, GBA* g) {
    int32_t signedOffset = thumbSignExtend(t & 0x7FF, 11);
    writeRegister32(PC, readRegister32(PC, g) + (signedOffset * 2), g);

}
void longBranchL(uint16_t t, GBA* g)
{
    uint16_t format = (t & 0xF800);
    uint16_t offset = t & 0x07FF;

    if (format == 0xF000)
    {
        int32_t high = thumbSignExtend(offset, 11);

        writeRegister32(
            LR,
            readRegister32(PC, g) + (high * 4096),
            g
        );
    }
    if (format == 0xF800) {
        uint32_t target =
            readRegister32(LR, g) + (offset << 1);

        uint32_t returnAddr =
            (readRegister32(PC, g) - 2) | 1;

        writeRegister32(LR, returnAddr, g);
        writeRegister32(PC, target, g);
    }
}
void sib(uint16_t, GBA* g) {
    softwareInterrupt(g);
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
    g->arm->cpuRegisters.Register[PC] = data & (g->arm->cpsr.T ? ~1u : ~3u);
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




