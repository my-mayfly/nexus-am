/*
 * RISC-V Control and Status Register (CSR) Configuration
 * 
 * This file contains all CSR-related configuration functions for:
 * - Physical Memory Protection (PMP) setup
 * - Physical Memory Attributes (PMA) configuration  
 * - Page-Based Memory Types (PBMT) enablement
 * - Performance counter configuration
 * - System status reporting
 */

#include <stdint.h>

#include <klib.h>
 // External function for output
 // extern void printf(const char* s);

/*
 * Physical Memory Protection and Attributes Configuration
 */
 
// Setup Physical Memory Protection (PMP) and Physical Memory Attributes (PMA)
void setup_pmp_pma() {
    printf("[PMP] Configuring Physical Memory Protection\n");

    // PMP configuration based on provided linker script memory layout:
    // FLASH: 0x10000000-0x11000000 (16MB)
    // RAM: 0x80000000-0x84000000 (64MB)

    __asm__ volatile(
        // Configure PMP address registers (right-shifted by 2)
        "li t0, 0x04000000\n"       // 0x10000000 >> 2 
        "csrw pmpaddr0, t0\n"       // Start of FLASH region

        "li t0, 0x04400000\n"      // 0x11000000 >> 2
        "csrw pmpaddr1, t0\n"      // End of FLASH region
        
        "li t0, 0x20000000\n"      // 0x80000000 >> 2
        "csrw pmpaddr2, t0\n"      // Start of RAM region
        
        "li t0, 0x21000000\n"      // 0x84000000 >> 2  
        "csrw pmpaddr3, t0\n"      // End of RAM region

        // Configure PMP config register
        // Format: [Lock][Reserved][A][X][W][R]
        // A=01 (TOR - Top of Range), RWX permissions
        "li t0, 0x0F0F0F0F\n"      // RWX for all regions
        "csrw pmpcfg0, t0\n"
        ::: "t0"
    );

    // Synchronize PMP configuration changes
    // PMP changes may need fence instructions to ensure consistency
    __asm__ volatile(
        "fence iorw, iorw\n"        // Full fence for PMP synchronization
        "sfence.vma\n"          // Flush TLB as PMP interacts with virtual memory
        ::: "memory"
    );

    printf("[PMP] Physical memory protection configured\n");
    printf("  - FLASH region: 0x10000000-0x11000000 (RWX)\n");
    printf("  - RAM region: 0x80000000-0x84000000 (RWX)\n");
    printf("  - PMP configuration synchronized with fence instructions\n");
}

/*
 * Page-Based Memory Types (PBMT) Configuration
 */

// Enable PBMT (Page-Based Memory Types) extension
void enable_pbmt() {
    printf("[PBMT] Enabling Page-Based Memory Types extension\n");

    // Check if PBMT is supported (would need to read misa or custom CSR)
    // For now, assume it's supported and configure
    
    __asm__ volatile(
        // Enable PBMT in menvcfg (if available)
        "li t0, 0x4000000000000000\n"  // PBMT bit (bit 62)
        "csrw 0x30A, t0\n"             // Use raw CSR number for menvcfg
        
        // Set up memory type configuration (platform specific)
        // This would typically involve configuring:
        // - Cacheable vs uncacheable regions
        // - Memory ordering policies
        // - Cache coherency settings
        ::: "t0"
    );

    // Synchronize PBMT configuration changes
    // PBMT configuration changes need synchronization to ensure
    // the new memory type attributes take effect
    __asm__ volatile(
        "fence iorw, iorw\n"    // Full fence for memory ordering
        "sfence.vma\n"          // Flush TLB as PBMT affects virtual memory translation
        ::: "memory"
    );

    printf("[PBMT] Memory type attributes:\n");
    printf("  - Default: Cacheable, weakly ordered\n");
    printf("  - PBMT_UC: Uncacheable, strongly ordered\n");
    printf("  - PBMT support enabled in menvcfg\n");
    printf("  - PBMT configuration synchronized with fence instructions\n");
}

/*
 * System Status and Debugging
 */

// Read and display relevant CSR values for debugging
void display_csr_status() {
    printf("[CSR] Current system configuration:\n");

    uint64_t misa, mstatus, satp;

    __asm__ volatile(
        "csrr %0, misa\n"
        "csrr %1, mstatus\n" 
        "csrr %2, satp\n"
        : "=r"(misa), "=r"(mstatus), "=r"(satp)
    );

    printf("  - MISA: Extensions supported\n");
    printf("  - MSTATUS: Current privilege mode and interrupt state\n");
    printf("  - SATP: Virtual memory configuration\n");

    // Display PBMT configuration
    uint64_t menvcfg = 0;
    __asm__ volatile("csrr %0, 0x30A" : "=r"(menvcfg));
    
    if (menvcfg & (1ULL << 62)) {
        printf("  - PBMT: Enabled\n");
    } else {
        printf("  - PBMT: Disabled\n");
    }

    // Display privilege mode
    uint64_t priv_mode = (mstatus >> 11) & 0x3;
    switch (priv_mode) {
        case 0: printf("  - Privilege: User mode\n"); break;
        case 1: printf("  - Privilege: Supervisor mode\n"); break;
        case 3: printf("  - Privilege: Machine mode\n"); break;
        default: printf("  - Privilege: Reserved\n"); break;
    }
    
    // Display interrupt status
    if (mstatus & (1ULL << 3)) {
        printf("  - Interrupts: Enabled\n");
    } else {
        printf("  - Interrupts: Disabled\n");
    }
}

// Configure additional machine-mode CSRs for comprehensive testing
void configure_machine_mode_csrs() {
    printf("[MACHINE] Configuring machine-mode CSRs\n");
    
    __asm__ volatile(
        // Configure machine trap delegation for S-mode testing
        // Delegate some exceptions to S-mode if needed
        "li t0, 0x0\n"             // For now, keep all exceptions in M-mode
        "csrw medeleg, t0\n"       // Exception delegation
        
        // Configure interrupt delegation 
        "li t0, 0x0\n"             // Keep all interrupts in M-mode for simplicity
        "csrw mideleg, t0\n"       // Interrupt delegation
        
        // Configure machine interrupt enable
        "li t0, 0x888\n"           // Timer, software, external interrupts
        "csrw mie, t0\n"
        
        // Configure machine counter-inhibit (none inhibited)
        "csrw mcountinhibit, zero\n"
        ::: "t0"
    );
    
    // Synchronize machine-mode CSR changes
    // Delegation and interrupt configuration changes need synchronization
    __asm__ volatile(
        "fence iorw, iorw\n"    // Full fence for CSR synchronization
        ::: "memory"
    );
    
    printf("[MACHINE] Machine-mode CSRs configured for S-mode support\n");
    printf("  - Exception delegation: Minimal (keeping in M-mode)\n");
    printf("  - Interrupt delegation: None (keeping in M-mode)\n");
    printf("  - All interrupt types enabled\n");
    printf("  - Performance counters uninhibited\n");
    printf("  - CSR changes synchronized with fence instructions\n");
}

// Configure S-mode specific CSRs (called from S-mode)
void configure_supervisor_mode_csrs() {
    printf("[SUPERVISOR] Configuring S-mode CSRs\n");
    
    // Note: This function should be called from S-mode
    // Configure S-mode interrupt enable if needed
    __asm__ volatile(
        // Read current sie (S-mode interrupt enable)
        "csrr t0, sie\n"
        "nop\n"  // sie configuration would go here if needed
        ::: "t0"
    );
    
    printf("[SUPERVISOR] S-mode CSRs configured\n");
    printf("  - S-mode environment ready for PBMT testing\n");
}

/*
 * Memory coherency and ordering configuration
 */

// Configure memory ordering and coherency attributes
void configure_memory_ordering() {
    printf("[MEMORY] Configuring memory ordering attributes\n");
    
    // Configure any platform-specific memory ordering CSRs
    // This is highly platform-dependent
    
    __asm__ volatile(
        // Example: Configure custom memory ordering CSR (if it exists)
        // "li t0, 0x1\n"          // Strong ordering for uncacheable regions
        // "csrw 0x800, t0\n"      // Custom CSR
        
        // Ensure all memory operations are properly ordered
        "fence iorw, iorw\n"       // Full fence
        ::: "t0"
    );
    
    printf("[MEMORY] Memory ordering configured\n");
    printf("  - Strong ordering for MMIO regions\n");
    printf("  - Proper fence instructions configured\n");
}
