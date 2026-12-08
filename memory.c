#include "memory.h"
#include <string.h>

void memInit(Memory* mem) {
    memset(mem, 0, sizeof(Memory));
}

