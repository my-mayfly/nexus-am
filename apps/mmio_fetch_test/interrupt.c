/*
 * RISC-V Interrupt and Exception Handling
 * 
 * This file implements interrupt handling for the MMU/PBMT test program,
 * adding complexity to test memory management behavior under interrupt
 * conditions.
 */
#include <stdint.h>
#include <klib.h>

/* External variables from main.c */
extern volatile uint64_t interrupt_count;
extern volatile uint64_t timer_interrupt_count;

/* RISC-V CSR definitions */
#define MCAUSE_INTERRUPT_BIT (1UL << 63)
#define MCAUSE_TIMER_INTERRUPT 7
#define MCAUSE_SOFTWARE_INTERRUPT 3
#define MCAUSE_EXTERNAL_INTERRUPT 11

/* Exception codes */
#define MCAUSE_INSTRUCTION_ACCESS_FAULT 1
#define MCAUSE_ILLEGAL_INSTRUCTION 2
#define MCAUSE_LOAD_ACCESS_FAULT 5
#define MCAUSE_STORE_ACCESS_FAULT 7
#define MCAUSE_INSTRUCTION_PAGE_FAULT 12
#define MCAUSE_LOAD_PAGE_FAULT 13
#define MCAUSE_STORE_PAGE_FAULT 15

/* Memory-mapped timer registers (platform dependent) */
#define MTIME_ADDRESS 0x200BFF8
#define MTIMECMP_ADDRESS 0x2004000

/*
 * Read current time from mtime register
 * Note: In real hardware, this would be memory-mapped
 * Here we simulate with rdtime instruction
 */
static inline uint64_t read_mtime() {
    uint64_t time;
    __asm__ volatile("rdtime %0" : "=r"(time));
    return time;
}

/*
 * Setup timer interrupt to fire after specified number of cycles
 */
void setup_timer_interrupt(uint64_t interval) {
    uint64_t current_time = read_mtime();
    uint64_t target_time = current_time + interval;
    
    // In real hardware, write to mtimecmp memory-mapped register
    // Here we simulate with CSR write (platform dependent)
    __asm__ volatile("csrw 0x321, %0" :: "r"(target_time)); // mtimecmp
    
    printf("[TIMER] Timer interrupt scheduled\n");
}

/*
 * Handle interrupt based on cause
 */
void handle_interrupt_c(uint64_t cause) {
    interrupt_count++;
    
    switch (cause) {
        case MCAUSE_TIMER_INTERRUPT:
            timer_interrupt_count++;
            printf("[IRQ] Timer interrupt handled\n");
            
            // Re-schedule next timer interrupt for continuous testing
            setup_timer_interrupt(1000);
            break;
            
        case MCAUSE_SOFTWARE_INTERRUPT:
            printf("[IRQ] Software interrupt handled\n");
            // Clear software interrupt pending bit
            __asm__ volatile("csrc mip, %0" :: "r"(0x8));
            break;
            
        case MCAUSE_EXTERNAL_INTERRUPT:
            printf("[IRQ] External interrupt handled\n");
            break;
            
        default:
            printf("[IRQ] Unknown interrupt type\n");
            break;
    }
}

/*
 * Handle exception based on cause, epc, and tval
 */
void handle_exception_c(uint64_t cause, uint64_t epc, uint64_t tval) {
    printf("[EXC] Exception occurred: ");
    
    switch (cause) {
        case MCAUSE_INSTRUCTION_ACCESS_FAULT:
            printf("Instruction access fault\n");
            printf("[EXC] Faulting address: virtual address fetch failed\n");
            break;
            
        case MCAUSE_ILLEGAL_INSTRUCTION:
            printf("Illegal instruction\n");
            printf("[EXC] Illegal instruction at EPC\n");
            break;
            
        case MCAUSE_LOAD_ACCESS_FAULT:
            printf("Load access fault\n");
            break;
            
        case MCAUSE_STORE_ACCESS_FAULT:
            printf("Store access fault\n");
            break;
            
        case MCAUSE_INSTRUCTION_PAGE_FAULT:
            printf("Instruction page fault\n");
            printf("[EXC] MMU/PBMT test - execution not allowed\n");
            printf("[EXC] This is expected for MMIO region test\n");
            break;
            
        case MCAUSE_LOAD_PAGE_FAULT:
            printf("Load page fault\n");
            break;
            
        case MCAUSE_STORE_PAGE_FAULT:
            printf("Store page fault\n");
            break;
            
        default:
            printf("Unknown exception\n");
            break;
    }
    __asm__ volatile("mv a0, %0; .word 0x0005006b" : :"r"(1));
    // For page faults in our test, we don't return - halt execution
    if (cause == MCAUSE_INSTRUCTION_PAGE_FAULT || 
        cause == MCAUSE_LOAD_PAGE_FAULT || 
        cause == MCAUSE_STORE_PAGE_FAULT) {
        printf("[EXC] Test completed - halting execution\n");
        while (1) {
            __asm__ volatile("wfi"); // Wait for interrupt
        }
    }
    
    // For other exceptions, we could potentially continue
    // by adjusting EPC, but for this test we halt
    printf("[EXC] Halting due to exception\n");
    while (1) {
        __asm__ volatile("wfi");
    }
}

/*
 * Get interrupt statistics for display
 */
void print_interrupt_stats() {
    // Simple statistics display
    // Note: Real integer-to-string conversion would be needed for proper display
    printf("Timer interrupts occurred during test\n");
    printf("Total interrupts handled during test\n");
}