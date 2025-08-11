/*
 * RISC-V SV39 Memory Management Unit Configuration
 * 
 * This file implements SV39 virtual memory management for testing:
 * 1. Different memory caching behaviors (cacheable vs uncacheable)
 * 2. PBMT (Page-Based Memory Types) extension
 * 3. Execute permissions for MMIO regions
 * 4. Support for Flash-to-RAM code relocation strategy
 * 
 * SV39 Virtual Address Layout (39 bits):
 * [38:30] VPN[2] - L1 page table index (9 bits)
 * [29:21] VPN[1] - L2 page table index (9 bits) 
 * [20:12] VPN[0] - L3 page table index (9 bits)
 * [11:0]  Offset - Page offset (12 bits)
 */
#include <stdint.h>
#include "mmu.h"

/* Page Table Entry (PTE) bit definitions for SV39 */
#define PTE_V (1L << 0)   /* Valid bit */
#define PTE_R (1L << 1)   /* Read permission */
#define PTE_W (1L << 2)   /* Write permission */
#define PTE_X (1L << 3)   /* Execute permission */
#define PTE_U (1L << 4)   /* User mode accessible */
#define PTE_G (1L << 5)   /* Global mapping */
#define PTE_A (1L << 6)   /* Accessed bit */
#define PTE_D (1L << 7)   /* Dirty bit */
/* PBMT field (bits 62:61) for Page-Based Memory Types */
#define PTE_PBMT(p) ((uint64_t)(p) << 61)

/* PBMT (Page-Based Memory Types) values */
#define PBMT_DEFAULT 0    /* Default caching behavior */
#define PBMT_UC      1    /* Uncacheable, strong ordering */

/* SATP register MODE field for SV39 */
#define SATP_MODE_SV39 8

#define PAGE_SIZE 4096L
#define PTES_PER_PT 512

/* 
 * L1 page table for SV39 (1GB mappings)
 * Aligned to 4KB boundary as required by RISC-V specification
 * Each entry maps 1GB of virtual address space
 */
static uint64_t l1_page_table[PTES_PER_PT] __attribute__((aligned(4096)));
static uint64_t l2_page_table_devices[PTES_PER_PT] __attribute__((aligned(4096)));
static uint64_t l2_page_table_devices1[PTES_PER_PT] __attribute__((aligned(4096)));
static uint64_t l2_page_table_ram[PTES_PER_PT] __attribute__((aligned(4096)));

/*
 * Install page table mappings for Flash-to-RAM relocation testing
 * 
 * Creates mappings that support both FLASH and RAM regions:
 * - FLASH region: 0x10000000-0x11000000 (where code initially resides)
 * - RAM region: 0x80000000-0x84000000 (where code will be relocated)
 */
void install_page_table() {
    l2_page_table_devices[(0x10000000UL >> 21) & 0x1FF] = 
        ((0x10000000UL >> 21) << 19) | PTE_V | PTE_X | PTE_R | PTE_W | PTE_A | PTE_D;

    l2_page_table_devices[(0x10200000UL >> 21) & 0x1FF] = 
        ((0x10200000UL >> 21) << 19) | PTE_V | PTE_X | PTE_R | PTE_W | PTE_A | PTE_D;

    l2_page_table_devices[(0x10400000UL >> 21) & 0x1FF] = 
        ((0x10400000UL >> 21) << 19) | PTE_V | PTE_X | PTE_R | PTE_W | PTE_A | PTE_D;

    l2_page_table_devices[(0x10600000UL >> 21) & 0x1FF] = 
        ((0x10600000UL >> 21) << 19) | PTE_V | PTE_X | PTE_R | PTE_W | PTE_A | PTE_D;

    l2_page_table_devices[(0x10800000UL >> 21) & 0x1FF] = 
        ((0x10800000UL >> 21) << 19) | PTE_V | PTE_X | PTE_R | PTE_W | PTE_A | PTE_D;

    /* CLINT: 0x38000000 - Uncacheable, RW only */
    l2_page_table_devices[(0x38000000UL >> 21) & 0x1FF] =
        ((0x38000000UL >> 21) << 19) | PTE_V | PTE_R | PTE_W | PTE_A | PTE_D; // | PTE_PBMT(PBMT_UC);
    /* BEU: 0x38010000 - Uncacheable, RW only */
    l2_page_table_devices[(0x38010000UL >> 21) & 0x1FF] = 
        ((0x38010000UL >> 21) << 19) | PTE_V | PTE_R | PTE_W | PTE_A | PTE_D; // | PTE_PBMT(PBMT_UC);

    /* IMSIC Machine: 0x3A800000 - Uncacheable, RW only */
    l2_page_table_devices[(0x3A800000UL >> 21) & 0x1FF] = 
        ((0x3A800000UL >> 21) << 19) | PTE_V | PTE_R | PTE_W | PTE_A | PTE_D; // | PTE_PBMT(PBMT_UC);

    /* IMSIC Supervisor/Guest: 0x3B000000 - Uncacheable, RW only */
    l2_page_table_devices[(0x3B000000UL >> 21) & 0x1FF] = 
        ((0x3B000000UL >> 21) << 19) | PTE_V | PTE_R | PTE_W | PTE_A | PTE_D; // | PTE_PBMT(PBMT_UC);
    
    /* PLIC: 0x3C000000 - Uncacheable, RW only */
    l2_page_table_devices[(0x3C000000UL >> 21) & 0x1FF] = 
        ((0x3C000000UL >> 21) << 19) | PTE_V | PTE_R | PTE_W | PTE_A | PTE_D; // | PTE_PBMT(PBMT_UC);

    /* UART: 0x40600000 - Uncacheable, RW only */
    l2_page_table_devices1[(0x40600000UL >> 21) & 0x1FF] = 
        ((0x40600000UL >> 21) << 19) | PTE_V | PTE_R | PTE_W | PTE_A | PTE_D; // | PTE_PBMT(PBMT_UC);

    /* L2 page table for RAM region - support both cacheable and uncacheable mappings */
    /* Cacheable RAM: 0x80000000 */
    l2_page_table_ram[(0x80000000UL >> 21) & 0x1FF] = 
        ((0x80000000UL >> 21) << 19) | PTE_V | PTE_X | PTE_R | PTE_W | PTE_A | PTE_D | PTE_PBMT(PBMT_DEFAULT);
    l2_page_table_ram[(0x80200000UL >> 21) & 0x1FF] = 
        ((0x80200000UL >> 21) << 19) | PTE_V | PTE_X | PTE_R | PTE_W | PTE_A | PTE_D | PTE_PBMT(PBMT_UC);

    l2_page_table_ram[(0x80400000UL >> 21) & 0x1FF] =
        ((0x80400000UL >> 21) << 19) | PTE_V | PTE_X | PTE_R | PTE_W | PTE_A | PTE_D | PTE_PBMT(PBMT_DEFAULT);

    l2_page_table_ram[(0x80500000UL >> 21) & 0x1FF] =
        ((0x80600000UL >> 21) << 19) | PTE_V | PTE_X | PTE_R | PTE_W | PTE_A | PTE_D | PTE_PBMT(PBMT_DEFAULT);

    /*
     * Mapping 1: FLASH region identity mapping
     * 0x10000000 → 0x10000000 (Identity mapping)
     * - Default caching behavior  
     * - Read, Write, Execute permissions
     * - L1 index: 0x10000000 >> 30 = 0x040
     * - Supports initial code execution and MMIO testing
     */
    // l1_page_table[(0x10000000UL >> 30) & 0x1FF] =
    //    ((0x10000000UL >> 30) << 28) | PTE_V | PTE_X | PTE_R | PTE_W | PTE_A;
    l1_page_table[(0x30000000UL >> 30) & 0x1FF] =
        (((uint64_t)l2_page_table_devices >> 12) << 10) | PTE_V;
    l1_page_table[(0x40000000UL >> 30) & 0x1FF] =
        (((uint64_t)l2_page_table_devices1 >> 12) << 10) | PTE_V;

    l1_page_table[(0x80000000UL >> 30) & 0x1FF] =
        (((uint64_t)l2_page_table_ram >> 12) << 10) | PTE_V;

    /*
     * Mapping 2: RAM region identity mapping  
     * 0x80000000 → 0x80000000 (Identity mapping)
     * - Cacheable (default PBMT)
     * - Read, Write, Execute permissions
     * - L1 index: 0x80000000 >> 30 = 0x200
     * - Supports relocated cacheable code execution
     */
    // l1_page_table[(0x80000000UL >> 30) & 0x1FF] =
    //     ((0x80000000UL >> 30) << 28) | PTE_V | PTE_X | PTE_R | PTE_W | PTE_A | PTE_D;

    /*
     * Mapping 3: RAM region with uncacheable attribute
     * 0x80000000 → 0x80000000 (Same physical as above)
     * - Uncacheable (PBMT_UC) - this creates an aliased mapping
     * - Read, Write, Execute permissions  
     * - This allows testing uncacheable fetch behavior in RAM
     * Note: This creates address space aliasing for PBMT testing
     */
    
    /*
     * Mapping 3: Specific PBMT uncacheable region
     * 0x80500000 → 0x80400000 (Same physical memory)
     * - Uncacheable (PBMT_UC) 
     * - Read, Write, Execute permissions
     * - This creates a separate virtual mapping for testing uncacheable fetch
     * Note: This will be a different L2/L3 mapping within the 1GB region
     */
    
    // For now, we'll use the same 1GB mapping but note that real PBMT 
    // differentiation would need finer-grained page table entries

    /* Instruction barrier - ensure instruction cache coherency */
    __asm__ volatile("fence.i" ::: "memory");
    
    /* 
     * Set SATP register to enable SV39 virtual memory:
     * [63:60] MODE = 8 (SV39)
     * [59:44] ASID = 0 (Address Space ID)
     * [43:0]  PPN = physical page number of page table
     */
    __asm__ volatile("csrw satp, %0" :: "r"(((uint64_t)SATP_MODE_SV39 << 60) | (((uint64_t)l1_page_table) >> 12)));
    
    /* Virtual memory barrier - flush TLB */
    __asm__ volatile("sfence.vma");
}