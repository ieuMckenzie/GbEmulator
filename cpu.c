#include <stdio.h>
#include <stdlib.h>
#include "cpu.h"
#include "memory.h"




#ifdef GB_DOCTOR
static void logState(CPU* c) {
    static FILE* logf = NULL;
    if (!logf) logf = fopen("log.txt", "w");
    fprintf(logf,
        "A:%02X F:%02X B:%02X C:%02X D:%02X E:%02X H:%02X L:%02X "
        "SP:%04X PC:%04X PCMEM:%02X,%02X,%02X,%02X\n",
        c->a, c->f, c->b, c->c, c->d, c->e, c->h, c->l, c->sp, c->pc,
        memRead(c->mem, c->pc),     memRead(c->mem, c->pc + 1),
        memRead(c->mem, c->pc + 2), memRead(c->mem, c->pc + 3));
}
#endif

void cpuInit(CPU* cpu, Memory* mem) {
    cpu->af = 0x01B0;
    cpu->bc = 0x0013;
    cpu->de = 0x00D8;
    cpu->hl = 0x014D;
    cpu->sp = 0xFFFE;
    cpu->pc = 0x0100;
    cpu->mem = mem;
}

static uint8_t fetch8(CPU* c) {
    return memRead(c->mem, c->pc++);
}

static uint16_t fetch16(CPU* c) {
    uint8_t lo = fetch8(c);
    uint8_t hi = fetch8(c);
    return (uint16_t)(hi << 8) | lo;
}

int emulateCycle(CPU* cpu) {
#ifdef GB_DOCTOR
    logState(cpu);                  // log BEFORE executing, as the reference log does
#endif

    // get op code

    uint8_t op = fetch8(cpu);


    switch (op) {
        case 0x00: return 4;
        case 0xC3: { cpu->pc = fetch16(cpu); break; }
        
        // ld r16 n16
        case 0x01: { cpu->bc = fetch16(cpu); return 12;}
        case 0x11: { cpu->de = fetch16(cpu); return 12;}
        case 0x21: { cpu->hl = fetch16(cpu); return 12;}
        case 0x31: { cpu->sp = fetch16(cpu); return 12;}
        
        // ld r8 e8
        case 0x47: { cpu->b = cpu->a; return 4;}

    default:
        fprintf(stderr, "unimplemented opcode 0x%02X at PC=%04X\n",
                op, (uint16_t)(cpu->pc - 1));
        exit(1);
    }
    return -1;
}


// int main() {
//     CPU cpu = {0};
//     cpu.af = 0x01B0;
//     // expect a == 0x01 and f == 0xB0
//     printf("a=%02X f=%02X\n", cpu.a, cpu.f);
//     cpu.hl = 0x1234;
//     // expect h == 0x12 and l == 0x34
//     printf("h=%02X l=%02X\n", cpu.h, cpu.l);
//     return 0;
// }

