#include <stdio.h>

#include "cpu.h"
#include "memory.h"

void cpuInit(CPU* cpu, Memory* mem) {
    
    cpu->mem = mem;
}

int main() {
    CPU cpu = {0};
    cpu.af = 0x01B0;
    // expect a == 0x01 and f == 0xB0
    printf("a=%02X f=%02X\n", cpu.a, cpu.f);
    cpu.hl = 0x1234;
    // expect h == 0x12 and l == 0x34
    printf("h=%02X l=%02X\n", cpu.h, cpu.l);
    return 0;
}