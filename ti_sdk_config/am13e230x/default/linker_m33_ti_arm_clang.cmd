-uinterruptVectors
--stack_size=0x1000
--heap_size=0x1000

MEMORY
{
    // AM13E23019
    RAM_S  : ORIGIN = 0x20000000 , LENGTH = 0x18000    // RAM Optimized for data access
    RAM_C  : ORIGIN = 0x00C18000 , LENGTH = 0x8000     // RAM Optimized for code execution. SRAM3 is mapped to C-BUS by default.
    FLASH  : ORIGIN = 0x00000000 , LENGTH = 0x80000


    // AM13E23018
    // RAM_S  : ORIGIN = 0x20000000 , LENGTH = 0x18000    // RAM Optimized for data access
    // RAM_C  : ORIGIN = 0x00C18000 , LENGTH = 0x8000     // RAM Optimized for code execution. SRAM3 is mapped to C-BUS by default.
    // FLASH  : ORIGIN = 0x00000000 , LENGTH = 0x40000


    // AM13E23017
    // RAM_S  : ORIGIN = 0x20000000 , LENGTH = 0x10000    // RAM Optimized for data access
    // FLASH  : ORIGIN = 0x00000000 , LENGTH = 0x40000
}

SECTIONS
{
    /* `__INT_VECS_START` symbol is used by `arch_interrupt.c` for m33 to set SCB VTOR. */
    .intvecs      : > 0, RUN_START(__INT_VECS_START)
    .text         : > FLASH, palign(8)
    .cinit        : > FLASH, palign(8)
    .rodata       : > FLASH, palign(8)
    .data         : > RAM_S
    .bss          : > RAM_S
    .sysmem       : > RAM_S
    .stack        : > RAM_S
    .vtable       : > RAM_S
    .binit        : > FLASH, palign(8)
    .TI.ramfunc   : load = FLASH, palign(8), run=RAM_C, table(BINIT)

}
