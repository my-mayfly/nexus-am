#include <stdint.h>
#include <stddef.h>
#include "mmu.h"
#include <klib.h>
#include "fetch_test.h"
#include "csr_config.h"
// Virtual address definitions adjusted for Flash-to-RAM relocation
#define RAM_FUNC_VA    0x80400000  // Cacheable RAM region
#define PBMT_FUNC_VA   0x80600000  // Uncacheable RAM region 
#define MMIO_FUNC_VA   0x10800000  // FLASH region (MMIO simulation)

volatile uint64_t interrupt_count = 0;
volatile uint64_t timer_interrupt_count = 0;

typedef int (*func_ptr_t)();
extern void switch_to_supervisor_mode(void);
extern void trap_init(void);
int main() {
    printf("\n=== RISC-V MMU/PBMT Instruction Fetch Pressure Test ===\n");
    printf("Using Flash-to-RAM code relocation strategy\n");
    printf("PBMT testing requires S-mode for proper MMU operation\n");

    // System setup phase in M-mode
    printf("\nPhase 1: M-mode System Initialization\n");
    printf("Setting up PMP/PMA and enabling PBMT...\n");
    setup_pmp_pma();
    enable_pbmt();

    printf("Initializing trap vectors and MMU...\n");
    trap_init();
    install_page_table();

    printf("System initialized with PBMT support\n");
    display_csr_status();

    // Code relocation phase (in M-mode)
    printf("\nPhase 2: Code Relocation\n");
    relocate_test_code();

    printf("\nPhase 3: Switching to S-mode for PBMT tests\n");
    printf("PBMT attributes only take effect in S-mode/U-mode\n");
    // __asm__ volatile("mv a0, %0; .word 0x0005006b" : :"r"(1));
    // Switch to Supervisor mode to execute the test
    switch_to_supervisor_mode();
    __asm__ volatile("mv a0, %0; .word 0x0005006b" : :"r"(1));
    // Should not reach here
    printf("ERROR: Returned from S-mode unexpectedly\n");
    //while (1);
    
    return 0;
}

// S-mode test function
void supervisor_mode_tests() {
    printf("\n=== Now running in S-mode ===\n");
    printf("PBMT attributes are now active!\n");
    
    // Configure S-mode specific settings
    configure_supervisor_mode_csrs();
    
    // Testing phase - now PBMT will actually work
    printf("\nS-mode Instruction Fetch Pressure Tests\n");
    
    // Test 1: Cacheable fetch pressure
    printf("\n1. Testing cacheable fetch pressure (PBMT active)\n");
    ram_func();
    
    // Test 2: Uncacheable fetch pressure - PBMT now works!
    printf("\n2. Testing uncacheable fetch pressure (PBMT_UC active)\n");
    pbmt_func();
    
    // Test 3: Cross-region fetch switching with real PBMT effects
    printf("\n3. Testing cross-region fetch switching (real PBMT switching)\n");
    fetch_switching_test();
    
    // Test 4: Speculative execution test
    printf("\n4. Testing speculative execution behavior\n");
    speculative_execution_test();
    
    // Test 5: IBuffer pressure test
    printf("\n5. Testing instruction buffer pressure\n");
    ibuffer_pressure_test();
    
    // Test 6: Dynamic fetch pattern test
    printf("\n6. Testing dynamic fetch patterns\n");
    dynamic_fetch_pattern_test();
    
    // Test 7: MMIO fetch (should fault) - page permissions now enforced
    printf("\n7. Testing MMIO fetch (should fault due to page permissions)\n");
    mmio_func();
    
    // Should not reach here
    printf("ERROR: MMIO fetch succeeded unexpectedly\n");
    while (1);
}