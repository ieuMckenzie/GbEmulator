#include "memory.h"
#include <stdio.h>
#include <string.h>

void memInit(Memory* mem) {
    memset(mem, 0, sizeof(Memory));
}


bool loadRom(Memory* mem, const char* path) {
    FILE* ptr = fopen(path, "rb");
    if(!ptr) {
        printf("error: No path");
        return false;
    }

    size_t n = fread(mem->rom, 1, sizeof(mem->rom), ptr);
    fclose(ptr);

    return n > 0;
}

uint8_t memRead(Memory* mem, uint16_t addr) {

    if(addr < 0x8000) return mem->rom[addr];
    if(addr < 0xA000) return mem->vram[addr - 0x8000];
    if(addr < 0xC000) return mem->externalRam[addr - 0xA000];
    if(addr < 0xE000) return mem->wRam[addr - 0xC000];
    if(addr < 0xFE00) return mem->wRam[addr - 0xE000];
    if(addr < 0xFEA0) return mem->oam[addr - 0xFE00];
    if (addr < 0xFF00) return 0xFF;                 
    if(addr < 0xFF80) {
#ifdef GB_DOCTOR
        if(addr == 0xFF44) return 0x90;
#endif
        return mem->io[addr - 0xFF00];
    }
    if (addr < 0xFFFF) return mem->hram[addr - 0xFF80];
    return mem->ie_reg;
}

void memWrite(Memory* mem, uint16_t addr, uint8_t value) {
    if(addr < 0x8000) { mem->rom[addr] = value; return; }
    if(addr < 0xA000) { mem->vram[addr - 0x8000] = value; return; }
    if(addr < 0xC000) { mem->externalRam[addr - 0xA000] = value; return; }
    if(addr < 0xE000) { mem->wRam[addr - 0xC000] = value; return; }
    if(addr < 0xFE00) { mem->wRam[addr - 0xE000] = value; return; }
    if(addr < 0xFEA0) { mem->oam[addr - 0xFE00] = value; return; }
    if(addr < 0xFF00) return;
    if(addr < 0xFF80) {
        if (addr == 0xFF02 && value == 0x81) {                // serial output for Blargg's tests
            putchar(mem->io[0x01]);
            fflush(stdout);
            mem->io[0x02] = value & 0x7F;
            return;
        }
        mem->io[addr - 0xFF00] = value;
    }
    if (addr < 0xFFFF) { mem->hram[addr - 0xFF80] = value; return; }
    mem->ie_reg = value; 
}

