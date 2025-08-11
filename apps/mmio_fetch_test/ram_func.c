/*
 * RAM Function - Cacheable fetch test
 * This file is compiled independently to 0x80400000 (cacheable RAM region)
 */

// External function for output from AM framework
// extern int printf(const char* format, ...);

// Main RAM function entry point
void ram_func() {
    // printf("[RAM] Starting cacheable fetch test\n");
    
    // Dense fetch sequence using C loop - avoids PC-relative jumps
    volatile int counter = 100;
    while (counter > 0) {
        counter--;
        // Inline assembly without labels - position independent
        __asm__ volatile("nop; nop; nop; nop" ::: "memory");
    }
    
    // printf("[RAM] Cacheable fetch test completed\n");
}