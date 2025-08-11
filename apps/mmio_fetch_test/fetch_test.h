/*
 * RISC-V Instruction Fetch Pressure Tests - Header File
 * 
 * Function declarations for all instruction fetch test cases
 */

#ifndef FETCH_TESTS_H
#define FETCH_TESTS_H

#include <stdint.h>
#include <stddef.h>
#include <klib.h>
/*
 * Basic fetch pressure tests for different memory types
 */
void ram_func();
void pbmt_func();
void mmio_func();

/*
 * Advanced fetch pressure test scenarios
 */
void fetch_switching_test();
void speculative_execution_test();
void ibuffer_pressure_test();
void dynamic_fetch_pattern_test();

/*
 * Binary loading functions for runtime deployment
 */
void relocate_test_code();
void load_binary_data(const uint8_t* src_data, void* dst, size_t size);


#endif /* FETCH_TESTS_H */