# .global _start
.global _trap_handler
.global trap_init
.global setup_interrupts
.global enable_interrupts
.global trigger_software_interrupt
.global switch_to_supervisor_mode

.section .entry, "ax"
# _start:
#     la sp, _stack_top
#     call main

trap_init:
    # Set trap vector to our enhanced handler
    la t0, _trap_handler
    csrw mtvec, t0
    ret

setup_interrupts:
    # Enable machine timer, software, and external interrupts in mie
    li t0, 0x888    # MIE.MTIE | MIE.MSIE | MIE.MEIE
    csrw mie, t0
    ret

enable_interrupts:
    # Enable interrupts globally in mstatus
    li t0, 0x8      # MIE bit in mstatus
    csrw mstatus, t0
    ret

trigger_software_interrupt:
    # Set software interrupt pending bit
    li t0, 0x8      # MSIP bit
    # Note: In real hardware, this would write to MSIP register
    # Here we simulate by directly setting mip
    csrw mip, t0
    ret

_trap_handler:
    # Save context - COMPLETE save of all registers
    addi sp, sp, -256
    sd x1, 0(sp)     # ra (return address)
    sd x2, 8(sp)     # sp (will be adjusted)
    sd x3, 16(sp)    # gp (global pointer)
    sd x4, 24(sp)    # tp (thread pointer)
    sd x5, 32(sp)    # t0
    sd x6, 40(sp)    # t1
    sd x7, 48(sp)    # t2
    sd x8, 56(sp)    # s0/fp (frame pointer)
    sd x9, 64(sp)    # s1
    sd x10, 72(sp)   # a0 (function argument)
    sd x11, 80(sp)   # a1 (function argument)
    sd x12, 88(sp)   # a2 (function argument)
    sd x13, 96(sp)   # a3 (function argument)
    sd x14, 104(sp)  # a4 (function argument)
    sd x15, 112(sp)  # a5 (function argument)
    # CRITICAL FIX: Save the missing registers x16-x31
    sd x16, 120(sp)  # a6 (function argument)
    sd x17, 128(sp)  # a7 (function argument)
    sd x18, 136(sp)  # s2 (saved register)
    sd x19, 144(sp)  # s3 (saved register)
    sd x20, 152(sp)  # s4 (saved register)
    sd x21, 160(sp)  # s5 (saved register)
    sd x22, 168(sp)  # s6 (saved register)
    sd x23, 176(sp)  # s7 (saved register)
    sd x24, 184(sp)  # s8 (saved register)
    sd x25, 192(sp)  # s9 (saved register)
    sd x26, 200(sp)  # s10 (saved register)
    sd x27, 208(sp)  # s11 (saved register)
    sd x28, 216(sp)  # t3 (temporary)
    sd x29, 224(sp)  # t4 (temporary)
    sd x30, 232(sp)  # t5 (temporary)
    sd x31, 240(sp)  # t6 (temporary)

    # Read mcause to determine interrupt/exception type
    csrr t0, mcause
    csrr t1, mepc
    csrr t2, mtval
    
    # Check if interrupt (MSB set) or exception
    li t3, 0x8000000000000000
    and t4, t0, t3
    bnez t4, handle_interrupt
    
handle_exception:
    # Handle exceptions (page faults, illegal instructions, etc.)
    mv a0, t0    # mcause
    mv a1, t1    # mepc  
    mv a2, t2    # mtval
    call handle_exception_c
    j restore_context

handle_interrupt:
    # Handle interrupts (timer, software, external)
    andi t0, t0, 0xFF    # Get interrupt number
    mv a0, t0
    call handle_interrupt_c

restore_context:
    # Restore context - COMPLETE restoration of all registers
    ld x1, 0(sp)     # ra (return address)
    ld x2, 8(sp)     # sp (will be adjusted)
    ld x3, 16(sp)    # gp (global pointer)
    ld x4, 24(sp)    # tp (thread pointer)
    ld x5, 32(sp)    # t0
    ld x6, 40(sp)    # t1
    ld x7, 48(sp)    # t2
    ld x8, 56(sp)    # s0/fp (frame pointer)
    ld x9, 64(sp)    # s1
    ld x10, 72(sp)   # a0 (function argument)
    ld x11, 80(sp)   # a1 (function argument)
    ld x12, 88(sp)   # a2 (function argument)
    ld x13, 96(sp)   # a3 (function argument)
    ld x14, 104(sp)  # a4 (function argument)
    ld x15, 112(sp)  # a5 (function argument)
    # CRITICAL FIX: Restore the missing registers x16-x31
    ld x16, 120(sp)  # a6 (function argument)
    ld x17, 128(sp)  # a7 (function argument)
    ld x18, 136(sp)  # s2 (saved register)
    ld x19, 144(sp)  # s3 (saved register)
    ld x20, 152(sp)  # s4 (saved register)
    ld x21, 160(sp)  # s5 (saved register)
    ld x22, 168(sp)  # s6 (saved register)
    ld x23, 176(sp)  # s7 (saved register)
    ld x24, 184(sp)  # s8 (saved register)
    ld x25, 192(sp)  # s9 (saved register)
    ld x26, 200(sp)  # s10 (saved register)
    ld x27, 208(sp)  # s11 (saved register)
    ld x28, 216(sp)  # t3 (temporary)
    ld x29, 224(sp)  # t4 (temporary)
    ld x30, 232(sp)  # t5 (temporary)
    ld x31, 240(sp)  # t6 (temporary)
    addi sp, sp, 256
    
    mret    # Return from trap

# Switch from M-mode to S-mode for PBMT testing
switch_to_supervisor_mode:
    # Configure mstatus for S-mode entry
    csrr t0, mstatus
    
    # Clear MPP field (bits 12:11) and set to 01 (S-mode)
    li t1, ~(3 << 11)    # Clear bits 12:11
    and t0, t0, t1
    li t1, (1 << 11)     # Set MPP to 01 (S-mode)
    or t0, t0, t1
    
    # Enable interrupts in S-mode by setting MPIE
    li t1, (1 << 7)      # MPIE bit
    or t0, t0, t1
    
    csrw mstatus, t0
    
    # Set up S-mode trap vector (delegate to M-mode for now)
    # In real implementation, you'd set stvec for S-mode traps
    
    # Set mepc to supervisor_mode_tests function
    la t0, supervisor_mode_tests
    csrw mepc, t0
    
    # Set up S-mode stack (use current stack for simplicity)
    # In production, you'd set up a separate S-mode stack
    
    # Enable S-mode interrupt delegation if needed
    # For this test, we keep all interrupts in M-mode
    
    # Switch to S-mode
    mret