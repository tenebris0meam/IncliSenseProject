#include "main.h"
#include <stdbool.h>

static bool init (void) {
    return true;
}

void main (void) {
    if (!init()) {
        ErrorHandler();
    }

    while (true) {
        asm("nop");
    }
}

__attribute__((noreturn)) void ErrorHandler (void) {
    while (true) {
        asm("nop");
    }
}