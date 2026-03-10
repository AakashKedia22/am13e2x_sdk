/*
 * Linker Command File for AM13E230X M33 Core - TI ARM Clang
 *
 * Memory Layout:
 * - FLASH: 512KB for code and read-only data
 * - RAM_S: 96KB System RAM optimized for data access (S-BUS)
 * - RAM_C: 32KB Code RAM optimized for code execution (C-BUS)
 *
 * Motor Control RAM Function Support (.motor_ctrl_ramfunc):
 * - High-priority motor control ISR functions are placed in .motor_ctrl_ramfunc section
 * - These functions are loaded from FLASH at boot time
 * - Copied to RAM_C via BINIT table by TI runtime (_c_int00)
 * - Executed from RAM for faster execution during motor control ISR
 *
 * Functions placed in RAM:
 * - ADC0_INT1_IRQHandler() - Main FOC ISR
 * - application_run() - FOC control loop
 * - motor1CtrlISR(), motor2CtrlISR() - Motor control ISRs
 *
 * To place a function in RAM, use:
 *   __attribute__((section(".motor_ctrl_ramfunc"))) void myFunction(void) { ... }
 * Or use the MOTOR_CTRL_RAMFUNC macro defined in the source files.
 */

/*
 * Linker Options:
 * -uinterruptVectors: Force inclusion of interrupt vector table symbol (prevents dead-stripping)
 * --stack_size: Reserve 4KB (0x1000) for the main stack
 * --heap_size: Reserve 4KB (0x1000) for dynamic memory allocation (malloc/free)
 */
-uinterruptVectors
--stack_size=0x1000
--heap_size=0x1000

/*
 * Memory Regions:
 *
 * ARM Cortex-M33 Harvard Architecture:
 * - C-BUS (Code Bus): Optimized for instruction fetch with single-cycle access
 * - S-BUS (System Bus): Optimized for data access with single-cycle access
 *
 * RAM_S (System RAM - S-BUS):
 *   Address: 0x20000000, Size: 96KB
 *   Purpose: Data storage (.data, .bss, .stack, .heap)
 *   Access: Single-cycle data read/write via S-BUS
 *
 * RAM_C (Code RAM - C-BUS):
 *   Address: 0x00C18000, Size: 32KB (SRAM3 mapped to C-BUS)
 *   Purpose: Time-critical code execution (.TI.ramfunc, .motor_ctrl_ramfunc)
 *   Access: Single-cycle instruction fetch via C-BUS
 *   Note: Functions here execute faster than from FLASH (no wait states)
 *
 * FLASH:
 *   Address: 0x00000000, Size: 512KB
 *   Purpose: Non-volatile storage for code and constants
 *   Access: May have wait states depending on clock frequency
 */
MEMORY
{
    RAM_S  : ORIGIN = 0x20000000 , LENGTH = 0x18000     /* 96KB System RAM on S-BUS for data */
    RAM_C  : ORIGIN = 0x00C18000 , LENGTH = 0x8000      /* 32KB Code RAM on C-BUS for fast code execution */

    FLASH : ORIGIN = 0x00000000 , LENGTH = 0x80000      /* 512KB Flash for code and read-only data */
}

SECTIONS
{
   /* Interrupt vector table - placed at address 0 */
   /* `__INT_VECS_START` symbol is used by `arch_interrupt.c` for m33 to set SCB VTOR. */
   .intvecs      : > 0, RUN_START(__INT_VECS_START)

   /* Code section - placed in FLASH */
   .text         : > FLASH, palign(8)

   /* C runtime initialization tables */
   .cinit        : > FLASH, palign(8)

   /* Read-only data (constants, strings) */
   .rodata       : > FLASH, palign(8)

   /* Initialized data - copied from FLASH to RAM at startup */
   .data         : > RAM_S

   /* Uninitialized data - zeroed at startup */
   .bss          : > RAM_S

   /* Motor control variables section */
   .motor_ctrl_vars : > RAM_S,
                      LOAD_START(__motor_ctrl_vars_start__),
                      LOAD_END(__motor_ctrl_vars_end__),
                      LOAD_SIZE(__motor_ctrl_vars_size__),
                      ALIGN(8)

   /* Estimator data section */
   est_data      : > RAM_S

   /* Dynamic memory allocation heap */
   .sysmem       : > RAM_S

   /* Stack */
   .stack        : > RAM_S

   /* Relocated vector table (if used) */
   .vtable       : > RAM_S

   /* Boot-time initialization table for RAM functions */
   .binit        : > FLASH, palign(8)

   /*
    * Standard TI RAM Functions Section (.TI.ramfunc)
    *
    * General-purpose RAM function section for any code that needs to run from RAM.
    * Use this section for non-motor-control functions that require fast execution.
    *
    * Usage: __attribute__((section(".TI.ramfunc"))) void myFunction(void) { ... }
    */
   .TI.ramfunc : load = FLASH, palign(8), run = RAM_C, table(BINIT),
                 LOAD_START(__TI_ramfunc_load_start),
                 LOAD_END(__TI_ramfunc_load_end),
                 RUN_START(__TI_ramfunc_run_start),
                 RUN_END(__TI_ramfunc_run_end),
                 LOAD_SIZE(__TI_ramfunc_size)

   /*
    * Motor Control RAM Functions Section (.motor_ctrl_ramfunc)
    *
    * High-priority motor control ISR functions are placed here for faster execution.
    * This is a custom section specifically for motor control code, providing:
    * - Clear separation from other RAM functions
    * - Dedicated size tracking for motor control code
    * - Better organization in map file for debugging
    * Exported Symbols (for debugging and runtime verification):
    * - __motor_ctrl_ramfunc_load_start: Start address in FLASH
    * - __motor_ctrl_ramfunc_load_end: End address in FLASH
    * - __motor_ctrl_ramfunc_run_start: Start address in RAM (RAM mode only)
    * - __motor_ctrl_ramfunc_run_end: End address in RAM (RAM mode only)
    * - __motor_ctrl_ramfunc_size: Total size in bytes
    *
    * Usage: MOTOR_CTRL_RAMFUNC void myFunction(void) { ... }
    *    or: __attribute__((section(".motor_ctrl_ramfunc"))) void myFunction(void) { ... }
    */

   /* =========================================================================
    * OPTION 1: RAM Execution (PRODUCTION - Default)
    * Uncomment this section for RAM execution (fastest)
    * ========================================================================= */
   .motor_ctrl_ramfunc : load = FLASH, palign(8), run = RAM_C, table(BINIT),
                         LOAD_START(__motor_ctrl_ramfunc_load_start),
                         LOAD_END(__motor_ctrl_ramfunc_load_end),
                         RUN_START(__motor_ctrl_ramfunc_run_start),
                         RUN_END(__motor_ctrl_ramfunc_run_end),
                         LOAD_SIZE(__motor_ctrl_ramfunc_size)
    
   /* =========================================================================
    * OPTION 2: FLASH Execution
    * Uncomment this section and comment OPTION 1 above for FLASH execution
    * =========================================================================
   .motor_ctrl_ramfunc : > FLASH, palign(8),
                         LOAD_START(__motor_ctrl_ramfunc_load_start),
                         LOAD_END(__motor_ctrl_ramfunc_load_end),
                         LOAD_SIZE(__motor_ctrl_ramfunc_size)
    */
}
