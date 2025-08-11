/*
 * RISC-V CSR Configuration - Header File
 * 
 * Function declarations for CSR setup and system configuration
 */

#ifndef CSR_CONFIG_H
#define CSR_CONFIG_H

#include <stdint.h>
#include <klib.h>

/*
 * Physical Memory Protection and Attributes
 */
void setup_pmp_pma();

/*
 * Page-Based Memory Types (PBMT) Configuration  
 */
void enable_pbmt();

/*
 * Performance Monitoring Setup
 */
void configure_performance_counters();
void read_performance_counters();

/*
 * System Status and Debugging
 */
void display_csr_status();
void configure_machine_mode_csrs();
void configure_supervisor_mode_csrs();

/*
 * Memory Ordering Configuration
 */
void configure_memory_ordering();

#endif /* CSR_CONFIG_H */