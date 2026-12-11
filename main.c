/*
gcc -std=c11 -Wall -DGB_DOCTOR -o gb main.c cpu.c memory.c
./gb ../gb-test-roms/cpu_instrs/individual/01-special.gb 
.././gameboy-doctor/gameboy-doctor log.txt cpu_instrs 1
*/

#include <stdio.h>
#include "cpu.h"
#include "memory.h"

static Memory mem;

int main(int argc, char** argv) {
    if(argc < 2) {
        fprintf(stderr, "usage: %s <rom.gb>\n", argv[0]);
        return 1;
    }
    CPU c = {0}; 
    
    memInit(&mem);
    if(!loadRom(&mem, argv[1])) return 1;
    cpuInit(&c, &mem);

    for (;;) emulateCycle(&c);
}