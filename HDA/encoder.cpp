#include "encoder.h"

/*
const char* thumb_instructions[] = {
    // Move/ALU operations (immediate or register)
    "MOV", "CMP", "ADD", "SUB", "ADC", "SBC", "AND", "EOR",
    "ORR", "BIC", "MVN", "TST", "NEG", "LSL", "LSR", "ASR",
    "ROR", "MUL",

    // Immediate variants
    "MOVS", "ADDS", "SUBS", "CMP", "CMN",

    // High register operations / BX
    "ADDH", "CMPH", "MOVH", "BX",

    // Load/store single data
    "LDR", "STR", "LDRB", "STRB", "LDRH", "STRH",
    "LDSB", "LDSH",

    // Load/store multiple
    "PUSH", "POP", "STMIA", "LDMIA",

    // PC-relative load
    "LDRPC",

    // SP-relative load/store and stack ops
    "ADDSP", "SUBSP",

    // Branch and control
    "B", "BL", "BLX", "BEQ", "BNE", "BCS", "BCC", "BMI", "BPL",
    "BVS", "BVC", "BHI", "BLS", "BGE", "BLT", "BGT", "BLE",
    "SWI",

    // Special
    "NOP",
};


*/

// Condition list
const char* conds[] = {
    "EQ","NE","CS","CC","MI","PL","VS","VC",
    "HI","LS","GE","LT","GT","LE","AL"
};
const int cond_count = 15;

uint32_t dProcessing(char* ops) { //ADD r1, r0, #0xF<<8
    uint32_t returnedVal = 0;
    char* operands[10];
    int op_count = 0;
    char* operand = strtok(ops, ", ");
    while (operand != NULL) {
        operands[op_count++] = operand;
        operand = strtok(NULL, ", ");
    }
    char sign = '#';
    for (int i = 0; i < op_count; i++){
        char* val = operands[i];
        if (val[0] == sign) {
            val++;
            
            long base = strtol(val, NULL, 0);
            if (op_count < 5)break;
            char* right = operands[4];
            long shift = right ? strtol(right, NULL, 0) : 0;
            shift /= 2;
            returnedVal |= ((1 & 0xF) << 25) | (base & 0xFF) | ((shift& 0x0F) << 8);
            break;
            //handle inter
        }
        if (i == 0) {
            int reg = atoi(val + 1);
            returnedVal |= ((reg & 0xF) << 12);
            continue;
        }
        if (i == 1) {
            int reg = atoi(val + 1);
            returnedVal |= ((reg & 0xF) << 16);
            continue;
        }
        if (i == 2) {
            int reg = atoi(val + 1);
            returnedVal |= (reg & 0xF);
            char* temp = operands[3];
            
            if (op_count == 5) {
               
                if (strcmp(temp, "LSR") == 0) {
                    returnedVal |= (1 << 5);
                }
                if (strcmp(temp, "ROR") == 0) {
                    returnedVal |= (2 << 5);
                }
                if (strcmp(temp, "ROR") == 0) {
                    returnedVal |= (3 << 5);
                }
                char* temp2 = operands[4];
                int regVal = atoi(temp2 + 1);
                returnedVal |= (regVal << 8);
                returnedVal |= (1 << 4);
                break;
                

            }
            else if(op_count == 4) {
                
                if (temp[0] == 'L' && temp[2] == 'R') {
                    returnedVal |= (1 << 5);
                }
                if (temp[0] == 'A' ) {
                    returnedVal |= (2 << 5);
                }
                if (temp[0] == 'R') {
                    returnedVal |= (3 << 5);
                }
                //char* temp2 = strtok(temp, "#");
                temp += 4;
                long base = strtol(temp, NULL, 0);
                returnedVal |= (base << 7);
                break;


            }
        }
        
    }
    
    return returnedVal;
}

uint32_t encode(char* instruction){
    char* word = strtok(instruction, " ");   // "SUBSGT"
    char* ops = strtok(NULL, "");    // "R3, R4, R5"

    char cond[3] = "EQ";
    bool set_flags = false;
    const char* instructions[] = { //37
        // Data processing
        "AND", "EOR", "SUB", "RSB", "ADD",
        "ADC", "SBC", "RSC", "TST", "TEQ",
        "CMP", "CMN", "ORR", "MOV", "BIC", "MVN",

        // Multiply
        "MUL", "MLA", "UMULL", "UMLAL", "SMULL", "SMLAL",

        // Load/store
        "LDR", "STR", "LDRB", "STRB", "LDRH", "STRH",
        "LDRSB", "LDRSH", "SWP",

        // Branch
        "B", "BL", "BX",

        // Status register
        "MRS", "MSR",

        // SWI
        "SWI"
    };

    const int instruction_count = sizeof(instructions) / sizeof(instructions[0]);

    

    // Try to match condition at the end
   int finallyIndex = 0;
    for (int i = 0; i < cond_count; i++) {
        size_t len = strlen(word);
        size_t clen = strlen(conds[i]);
        if (len >= clen &&
            strcmp(word + len - clen, conds[i]) == 0) {
            finallyIndex = i;
            strcpy(cond, conds[i]);
            word[len - clen] = '\0'; // trim condition
            break;
        }
    }

    // Check for trailing S
    size_t len = strlen(word);
    if (len > 0 && word[len-1] == 's') {
        set_flags = true;
        word[len-1] = '\0';
    }
    int index = 37;
    for (int i = 0; i < 37; i++){
        if (strcmp(word, instructions[i]) == 0) {
            index = i;
            break;
        }

    }
    if (index == 37) return 0xFFFFFFFF;
    switch (index){
    case 0: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;
       

    }
    case 1: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;


    }
    case 2: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;


    }
    case 3: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;


    }
    case 4: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;


    }
    case 5: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;


    }
    case 6: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;
    }
    case 7: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;


    }
    case 8: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;


    }
    case 9: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;


    }
    case 10: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;


    }
    case 11: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;


    }
    case 12: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;


    }
    case 13: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;
    }
    case 14: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;
    }
    case 15: {
        uint32_t base = dProcessing(ops);
        base |= ((finallyIndex & 0xF) << 28) | ((index & 0xF) << 21);
        if (set_flags) base |= (1 << 20);
        return base;
    }

    default:
        break;
    }
	


	return 0;
}

uint16_t encode(char* instruction, bool overload){
    char* word = strtok(instruction, " ");   // "SUBSGT"
    char* ops = strtok(NULL, "");    // "R3, R4, R5"
    const char* thumb_instructions[] = {
        // Move/ALU operations (immediate or register)
        "MOV", "CMP", "ADD", "SUB", "ADC", "SBC", "AND", "EOR",
        "ORR", "BIC", "MVN", "TST", "NEG", "LSL", "LSR", "ASR",
        "ROR", "MUL",

        // Immediate variants
        "MOVS", "ADDS", "SUBS", "CMP", "CMN",

        // High register operations / BX
        "ADDH", "CMPH", "MOVH", "BX",

        // Load/store single data
        "LDR", "STR", "LDRB", "STRB", "LDRH", "STRH",
        "LDSB", "LDSH",

        // Load/store multiple
        "PUSH", "POP", "STMIA", "LDMIA",

        // PC-relative load
        "LDRPC",

        // SP-relative load/store and stack ops
        "ADDSP", "SUBSP",

        // Branch and control
        "B", "BL", "BLX", "BEQ", "BNE", "BCS", "BCC", "BMI", "BPL",
        "BVS", "BVC", "BHI", "BLS", "BGE", "BLT", "BGT", "BLE",
        "SWI",

        // Special
        "NOP",
    };
    const int instruction_count = sizeof(thumb_instructions) / sizeof(thumb_instructions[0]);
    int index = 37;
    for (int i = 0; i < 37; i++) {
        if (strcmp(word, thumb_instructions[i]) == 0) {
            index = i;
            break;
        }

    }
    if (index == 37) return 0xFFFFFFFF;

    return 0;
}
