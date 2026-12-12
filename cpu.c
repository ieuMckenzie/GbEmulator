#include <stdbool.h>
#include <stdint.h>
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

    cpu->IME = false;

    cpu->mem = mem;
}

/* ------- FLAGS ---------*/
void setFlag(CPU* cpu, uint8_t flag, bool set) {
    if (set) {
        cpu->f |= flag;
    }
    else cpu->f &= ~flag;
}

bool getFlag(CPU* cpu, uint8_t flag) {
    return (cpu->f & flag) != 0;
}


/* ------- Fetch ---------*/
static uint8_t fetch8(CPU* c) {
    return memRead(c->mem, c->pc++);
}

static uint16_t fetch16(CPU* c) {
    uint8_t lo = fetch8(c);
    uint8_t hi = fetch8(c);
    return (uint16_t)(hi << 8) | lo;
}


/*----- READ & WRITE -------*/
static uint8_t read(CPU* cpu, uint16_t adder) {
    return memRead(cpu->mem, adder);
}


static void write(CPU* cpu, uint16_t adder, uint8_t val) {
    memWrite(cpu->mem, adder, val);
}


static uint8_t inc8(CPU* cpu, uint8_t value) {
    setFlag(cpu, FLAG_H, (value & 0xF) == 0xF);
    value++;
    setFlag(cpu, FLAG_Z, value==0);
    setFlag(cpu, FLAG_N, false);
    return value;
}

static uint8_t dec8(CPU *cpu, uint8_t value) {
    setFlag(cpu, FLAG_H, (value & 0xF) == 0);
    value--;
    setFlag(cpu, FLAG_Z, value == 0);
    setFlag(cpu, FLAG_N, true);
    return value;
}

static void or8(CPU* cpu, uint8_t val) {
    uint8_t res = cpu->a | val;
    cpu->a = res;
    setFlag(cpu, FLAG_Z, res == 0);
    setFlag(cpu, FLAG_N, false);
    setFlag(cpu, FLAG_H, false);
    setFlag(cpu, FLAG_C, false);
}

static void xor8(CPU* cpu, uint8_t val) {
    uint8_t res = cpu->a ^ val;
    cpu->a = res;
    setFlag(cpu, FLAG_Z, res == 0);
    setFlag(cpu, FLAG_N, false);
    setFlag(cpu, FLAG_H, false);
    setFlag(cpu, FLAG_C, false);
}

static void and8(CPU* cpu, uint8_t val) {
    uint8_t res = cpu->a & val;
    cpu->a = res;

    setFlag(cpu, FLAG_Z, res == 0);
    setFlag(cpu, FLAG_N, false);
    setFlag(cpu, FLAG_H, true);
    setFlag(cpu, FLAG_C, false);
}

static void push16(CPU* cpu, uint16_t val) {
    cpu->sp -= 2;
    write(cpu, cpu->sp, val & 0xFF);
    write(cpu, cpu->sp + 1, (val >> 8) & 0xFF);
}

static uint16_t pop16(CPU* cpu) {
    uint8_t low = read(cpu, cpu->sp);
    uint8_t high = read(cpu, cpu->sp + 1);
    cpu->sp += 2;
    return (uint16_t)(high<<8) | low;
}


static void sub8(CPU* cpu, uint8_t val) {
    setFlag(cpu, FLAG_H, (cpu->a & 0xF) < (val & 0xF));
    setFlag(cpu, FLAG_C, cpu->a < val);
    cpu->a = cpu->a - val;
    setFlag(cpu, FLAG_N, true);
    setFlag(cpu, FLAG_Z, cpu->a == 0);
}

static void add8(CPU* cpu, uint8_t val) {
    uint16_t res = cpu->a + val;
    setFlag(cpu, FLAG_H, ((cpu->a & 0xF) + (val & 0xF)) > 0xF);
    setFlag(cpu, FLAG_C, (res > 0xFF));
    cpu->a = (uint8_t)res;
    setFlag(cpu, FLAG_N, false);
    setFlag(cpu, FLAG_Z, cpu->a == 0);
}


static void cmp8(CPU* cpu, uint8_t val) {
    uint8_t a = cpu->a;
    sub8(cpu, val);
    cpu->a = a;
}


int emulateCycle(CPU* cpu) {
#ifdef GB_DOCTOR
    logState(cpu);                  // log BEFORE executing
#endif

    // get op code

    uint8_t op = fetch8(cpu);


    switch (op) {
        case 0x00: return 4;
        case 0xC3: { cpu->pc = fetch16(cpu); break; }

        //ld r8 n8
        case 0x3E: { cpu->a = fetch8(cpu); return 8; }
        case 0x06: { cpu->b = fetch8(cpu); return 8; }
        case 0x0E: { cpu->c = fetch8(cpu); return 8; }

        
        // ld r16 n16
        case 0x01: { cpu->bc = fetch16(cpu); return 12; }
        case 0x11: { cpu->de = fetch16(cpu); return 12; }
        case 0x21: { cpu->hl = fetch16(cpu); return 12; }
        case 0x31: { cpu->sp = fetch16(cpu); return 12; }
        
        // ld r8 e8
        case 0x47: { cpu->b = cpu->a; return 4; }
        case 0x78: { cpu->a = cpu->b; return 4; }
        case 0x7C: { cpu->a = cpu->h; return 4; }
        case 0x7D: { cpu->a = cpu->l; return 4; }



        case 0x2A: { cpu->a = read(cpu, cpu->hl); cpu->hl++; return 8; }
        
        // ld r16 a
        case 0x12: { write(cpu, cpu->de, cpu->a); return 4; }
        
        // INC r8
        case 0x14: { cpu->d = inc8(cpu, cpu->d); return 4;}
        case 0x1C: { cpu->e = inc8(cpu, cpu->e); return 4; } 
        case 0x24: { cpu->h = inc8(cpu, cpu->h); return 4;}
        case 0x2C: { cpu->l = inc8(cpu, cpu->l); return 4; } 

        // inc r16
        case 0x13: { cpu->de++; return 8; } 



        // nz e8: nz == execute if z is not set
        case 0x20: { 
            int8_t offset = fetch8(cpu);
            if(!getFlag(cpu, FLAG_Z)){
                cpu->pc += offset;
                return 12;
            }
            return 8;
        }

         case 0x28: { 
            int8_t offset = fetch8(cpu);
            if(getFlag(cpu, FLAG_Z)) {
                cpu->pc += offset;
                return 12;
            }
            return 8;
        }


 

        // CLEAR IME
        case 0xF3: { cpu->IME = false; return 4; }
        
        //ld [hli] a
        case 0x22: { memWrite(cpu->mem, cpu->hl, cpu->a); cpu->hl++; return 8; }


        //LD [a16], A
        case 0xEA: { memWrite(cpu->mem, fetch16(cpu), cpu->a); return 16; }

        //LD A, [a16]
        case 0xFA: { cpu->a = memRead(cpu->mem, fetch16(cpu)); return 16; }

        //LD A, [r16]
        case 0x1A: { cpu->a = memRead(cpu->mem, cpu->de); return 8; }

        // ldh a8 a
        case 0xE0: { write(cpu, 0xFF00 + fetch8(cpu), cpu->a); return 8; }

        //ldh a a8
        case 0xF0: { cpu->a = read(cpu, 0xFF00 + fetch8(cpu)); return 8; }



        //CALL a16
        case 0xCD: {
            uint16_t addr = fetch16(cpu);
            push16(cpu, cpu->pc);
            cpu->pc = addr;
            return 24;
        }

        // return
        case 0xC9: { cpu->pc = pop16(cpu); return 16; }
        
        // jr 
        case 0x18: { int8_t jr = (int8_t)fetch8(cpu); cpu->pc += jr; return 12; }

        //push
        case 0xF5: { push16(cpu, cpu->af); return 16; }
        case 0xC5: { push16(cpu, cpu->bc); return 16; }
        case 0xE5: { push16(cpu, cpu->hl); return 16; }//push HL

        // pop
        case 0xF1: {cpu->af = pop16(cpu) & 0xFFF0; return 12; } // clear bottom lower bits of f
        case 0xC1: { cpu->bc = pop16(cpu); return 12; }
        case 0xE1: { cpu->hl = pop16(cpu); return 12; }

        case 0x03: { cpu->bc++; return 8; }
        case 0x23: { cpu->hl++; return 8; }

               // dec8
        case 0x05: { cpu->b = dec8(cpu, cpu->b); return 4;}
        case 0x0D: { cpu->c = dec8(cpu, cpu->c); return 4;}

        case 0xC6: { add8(cpu, fetch8(cpu)); return 8;}

        // or
        case 0xB1: { or8(cpu, cpu->c); return 4; }

        // xor
        case 0xA9: { xor8(cpu, cpu->c); return 4; }


        // CP
        case 0xFE: { cmp8(cpu, fetch8(cpu)); return 8; }//cp a n8

        // AND
        case 0xE6: { and8(cpu, fetch8(cpu)); return 8; }

        case 0xC4: {             
            int8_t offset = fetch16(cpu);
            if(!getFlag(cpu, FLAG_Z)) {
                push16(cpu, cpu->pc);
                cpu->pc += offset;
                return 24;
            }
            return 12;
        }


        //ld [hl] a
        case 0x77: { memWrite(cpu->mem, cpu->hl , cpu->a); return 8; }



        //LD B, n8

 //     0000    0000    0000    0000

    default:
        fprintf(stderr, "\n\n\033[32munimplemented opcode 0x%02X at PC=%04X\033[0m\n\n\n",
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

