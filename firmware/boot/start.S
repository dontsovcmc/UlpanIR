/* Bootloader startup (replaces vendor/ch592/Startup/startup_CH592.S for boot.elf only).
 *
 * The WCH startup enters main with `mret` and mstatus = 0x88: MPP = 0, so main runs in USER mode. The bootloader
 * then jumps into the application's startup, which writes mtvec, mstatus, 0x804, 0xbc0 — machine-mode CSRs:
 * in user mode that traps, and the chip ended in the bootloader's `for (;;)` after the jump (board v0.1,
 * 15.12.2026: dpc 0x940 = that loop, mepc inside the app's handle_reset, mstatus.MPP = user).
 * Here main is called in MACHINE mode with interrupts off, so the application starts as after a reset.
 * No vector table, no interrupts: a fault in the bootloader goes to the reset mtvec. */
	.section .init,"ax",@progbits
	.global _start
	.align 1
_start:
	j handle_reset

	.section .handle_reset,"ax",@progbits
	.align 1
handle_reset:
.option push
.option norelax
	la gp, __global_pointer$
.option pop
	la sp, _eusrstack
	csrci mstatus, 0x8        /* MIE off (its reset value; stated, not assumed) */

	/* .highcode to RAM: the ISP592 flash routines run from there */
	la a0, _highcode_lma
	la a1, _highcode_vma_start
	la a2, _highcode_vma_end
	bgeu a1, a2, 2f
1:
	lw t0, (a0)
	sw t0, (a1)
	addi a0, a0, 4
	addi a1, a1, 4
	bltu a1, a2, 1b
2:
	/* .data is empty in the bootloader (checked by the Makefile); clear .bss */
	la a0, _sbss
	la a1, _ebss
	bgeu a0, a1, 2f
1:
	sw zero, (a0)
	addi a0, a0, 4
	bltu a0, a1, 1b
2:
	call main
3:
	j 3b
