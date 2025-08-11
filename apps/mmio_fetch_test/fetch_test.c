/*
 * RISC-V Instruction Fetch Pressure Tests
 * 
 * This file contains all the instruction fetch test cases designed to
 * stress different memory types and microarchitectural components:
 * - Cacheable vs uncacheable fetch behavior
 * - Cross-region fetch switching  
 * - Speculative execution testing
 * - Instruction buffer pressure scenarios
 * - Branch prediction stress tests
 * - Runtime code relocation for testing different memory regions
 */

#include <stdint.h>
#include "mmu.h"
#include "fetch_test.h"

#include <klib.h>
// External function for output
// extern void printf(const char* s);

// Virtual address definitions for tests (based on linker script)
#define RAM_FUNC_VA    0x80400000  // In RAM region
#define PBMT_FUNC_VA   0x80500000  // Also in RAM, will be mapped as uncacheable
#define MMIO_FUNC_VA   0x10800000  // In FLASH region, used as MMIO test

// Code relocation destinations
#define CODE_SIZE_MAX  1024        // Maximum size for each test function

// Function pointer type
typedef int (*func_ptr_t)();

// External symbols from assembly .incbin files
extern uint8_t ram_func_image, ram_func_image_end;
extern uint8_t pbmt_func_image, pbmt_func_image_end;

/*
 * Code Relocation Functions
 * These functions handle runtime code copying for multi-region testing
 */

void load_function_binary(uint8_t *image_start, uint8_t *image_end, void *dest_addr) {
    printf("[RELOCATE] Copying binary function...\n");
    uint8_t *copy_dest = (uint8_t *)dest_addr;
    
    size_t size = image_end - image_start;
    memcpy(copy_dest, image_start, size);
    
    printf("[RELOCATE] Copy finished\n");
    // Instruction cache invalidate to ensure new code is visible
    __asm__ volatile("fence.i" ::: "memory");
}

// Load pre-built binary functions to target locations
void relocate_test_code() {
    printf("[RELOCATE] Starting binary function loading\n");
    
    // Load RAM function to cacheable region
    printf("[RELOCATE] Loading RAM function to 0x80400000\n");
    load_function_binary(&ram_func_image, &ram_func_image_end, (void*)RAM_FUNC_VA);
    
    // Load PBMT function to uncacheable region  
    printf("[RELOCATE] Loading PBMT function to 0x80500000\n");
    load_function_binary(&pbmt_func_image, &pbmt_func_image_end, (void*)PBMT_FUNC_VA);
    
    printf("[RELOCATE] MMIO function remains in FLASH region\n");
    
    printf("[RELOCATE] Binary loading completed\n");
}

/*
 * MMIO Function (remains in FLASH region)
 */

// MMIO region - should fault on instruction fetch
__attribute__((section(".text")))
void mmio_func_template() {
    printf("[MMIO] ERROR: This should not execute\n");
}

/*
 * Public interface functions (called after loading)
 */

void ram_func() {
    ((func_ptr_t)RAM_FUNC_VA)();
}

void pbmt_func() {
    ((func_ptr_t)PBMT_FUNC_VA)();
}

void mmio_func() {
    mmio_func_template();
}

/*
 * Advanced fetch pressure tests
 * These create complex scenarios to stress the processor's fetch pipeline
 */

// Test 4: Cross-region fetch switching pressure
void fetch_switching_test() {
    printf("[SWITCH] Starting cross-region fetch switching test\n");
    
    volatile int iterations = 20;
    for (int i = 0; i < iterations; i++) {
        // Rapidly switch between different memory regions
        // This forces the processor to fetch from different PBMT types
        
        printf("  Switch iteration: cacheable -> uncacheable\n");
        
        // Jump to cacheable region and back
        ((func_ptr_t)RAM_FUNC_VA)();
        
        // Brief work to separate the calls
        for (volatile int j = 0; j < 10; j++);
        
        printf("  Switch iteration: uncacheable -> cacheable\n");
        
        // Jump to uncacheable region and back  
        ((func_ptr_t)PBMT_FUNC_VA)();
        
        // Brief work
        for (volatile int j = 0; j < 10; j++);
    }
    
    printf("[SWITCH] Cross-region switching test completed\n");
}

// Test 5: Speculative execution test with conditional MMIO access
void speculative_execution_test() {
    printf("[SPEC] Starting speculative execution test\n");
    
    volatile int condition = 1; // This will make branch predictable
    
    // Test if processor speculatively fetches MMIO instructions
    for (int i = 0; i < 50; i++) {
        __asm__ volatile(
            "beqz %0, 1f\n"         // Predictable taken branch
            "nop; nop; nop\n"       // Safe path instructions
            "j 2f\n"                // Jump over dangerous code
            "1:\n"
            // This code should never be reached, but might be speculatively fetched
            "li t0, 0x10800000\n"   // MMIO address
            "jalr t0\n"             // Would jump to MMIO region
            "2:\n"
            "nop\n"
            : : "r"(condition) : "t0"
        );
        
        // Vary the condition occasionally to test branch predictor
        if (i == 25) {
            condition = 1; // Keep it predictable for this test
        }
    }
    
    printf("[SPEC] Speculative execution test completed\n");
}

// Test 6: Instruction buffer pressure with dense branches
void ibuffer_pressure_test() {
    printf("[IBUF] Starting instruction buffer pressure test\n");
    
    // Create complex control flow to stress instruction buffer
    volatile int x = 10, y = 5, z = 3;
    
    __asm__ volatile(
        "mv t0, %0\n"               // Use x as base loop counter
        "mv t1, %1\n"               // Use y as comparison value
        "mv t2, %2\n"               // Use z as threshold
        "1:\n"
        // Dense branch sequence - stress instruction fetch and prediction
        "beq t0, t1, 2f\n"         // Branch 1
        "blt t0, t1, 3f\n"         // Branch 2
        "bge t0, t2, 4f\n"         // Branch 3
        "bne t1, t2, 5f\n"         // Branch 4
        "j 6f\n"                   // Unconditional jump
        "2:\n"
        "addi t1, t1, 1\n"
        "nop; nop; nop; nop\n"     // Fill fetch width
        "j 6f\n"
        "3:\n"
        "addi t1, t1, -1\n"
        "nop; nop\n"
        "j 6f\n"
        "4:\n"
        "addi t2, t2, 1\n"
        "nop; nop; nop\n"
        "j 6f\n"
        "5:\n"
        "addi t2, t2, -1\n"
        "nop\n"
        "6:\n"
        // More complex jumps to different distances
        "addi t0, t0, -1\n"
        "bnez t0, 1b\n"            // Back to start
        : : "r"(x), "r"(y), "r"(z) : "t0", "t1", "t2", "memory"
    );
    
    printf("[IBUF] Instruction buffer pressure test completed\n");
}

// Test 7: Dynamic fetch pattern switching
void dynamic_fetch_pattern_test() {
    printf("[DYNAMIC] Starting dynamic fetch pattern test\n");
    
    // Alternate between different fetch patterns rapidly
    for (int phase = 0; phase < 5; phase++) {
        printf("  Phase: Dense sequential fetches\n");
        
        // Phase 1: Dense sequential instructions
        __asm__ volatile(
            "li t0, 50\n"
            "1:\n"
            "addi t0, t0, -1\n"
            "add t1, t0, t0\n"      // Sequential ALU ops
            "sub t2, t1, t0\n"
            "mul t3, t2, t0\n"
            "bnez t0, 1b\n"
            ::: "t0", "t1", "t2", "t3", "memory"
        );
        
        printf("  Phase: Sparse branching pattern\n");
        
        // Phase 2: Sparse branches with long distances
        __asm__ volatile(
            "li t0, 25\n"
            "2:\n"
            "nop; nop; nop; nop; nop; nop; nop; nop\n"  // Fill fetch pipeline
            "beqz t0, 3f\n"         // Long forward branch
            "nop; nop; nop; nop; nop; nop; nop; nop\n"
            "nop; nop; nop; nop; nop; nop; nop; nop\n"
            "addi t0, t0, -1\n"
            "j 2b\n"
            "3:\n"
            "nop\n"
            ::: "t0", "memory"
        );
    }
    
    printf("[DYNAMIC] Dynamic fetch pattern test completed\n");
}