#ifndef MEMORY_H
#define MEMORY_H

#include <stdint.h>
#include <stdbool.h>


typedef struct Memory {
    uint8_t rom[0x8000];
    uint8_t vram[0x2000];
    uint8_t externalRam[0x2000];
    uint8_t wRam[0x2000];
    uint8_t eram[0x2000];
    uint8_t oam[0xa0];
    uint8_t io[0x80];
    uint8_t hram[0x7f];
    uint8_t ie_reg;
} Memory;

void memInit(Memory* mem);
bool loadRom(Memory* mem, const char* path);
uint8_t memRead(Memory* mem, uint16_t addr);
void memWrite(Memory* mem, uint16_t addr, uint8_t value);


#endif