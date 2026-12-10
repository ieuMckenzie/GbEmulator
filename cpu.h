#ifndef CPU_H
#define CPU_H

#include <stdint.h>
#include <stdbool.h>

#define REG_PAIR(high, low, pair) \
    union {                       \
        struct {                  \
            uint8_t low;          \
            uint8_t high;         \
        };                        \
        uint16_t pair;            \
    }

#define FLAG_Z 0x80
#define FLAG_N 0x40
#define FLAG_H 0x20
#define FLAG_C 0x10

struct Memory;

typedef struct CPU{
    REG_PAIR(a, f, af); 
    REG_PAIR(b, c, bc);  
    REG_PAIR(d, e, de);  
    REG_PAIR(h, l, hl);  

    uint16_t sp;      
    uint16_t pc;      
    
    bool IME;

    struct Memory* mem;
    
} CPU;

void cpuInit(CPU* cpu, struct Memory* mem);

int emulateCycle(CPU* cpu);


#endif