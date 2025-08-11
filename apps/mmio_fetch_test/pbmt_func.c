/*
 * PBMT Function - Uncacheable fetch test  
 * This file is compiled independently to 0x80500000 (uncacheable RAM region)
 */

// External function for output from AM framework
// extern int printf(const char* format, ...);

// Main PBMT function entry point
void pbmt_func() {
    // printf("[PBMT] Starting uncacheable fetch test\n");
    
    // Complex branch pattern using C control flow - avoids PC-relative jumps
    volatile int t0 = 50, t1 = 25;
    while (t0 > 0) {
        if (t0 == t1) {
            __asm__ volatile("nop; nop" ::: "memory");
        } else if (t0 != t1) {
            __asm__ volatile("nop; nop; nop" ::: "memory");  
        }
        t0--;
        t1--;
        
        // Additional fetch pressure without labels
        __asm__ volatile("nop; nop; nop; nop" ::: "memory");
    }
    
    // printf("[PBMT] Uncacheable fetch test completed\n");
}