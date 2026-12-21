# Flash operation for CH5xx (CH592) run from RAM by the stand over RVSWD (stand/src/port/ch5xx_loader.h).
# One call = one operation, then ebreak (dcsr.ebreakm = 1: back to debug mode):
#  - a2 = 0: CRC32 (zlib) of a5 bytes of memory from a0 -> a0 (flash read through the memory bus, flash controller
#    closed for writing: an independent check of what was written);
#  - a4 = 0: erase at a0 with command a2 (0x20 4K / 0xd8 64K / 0x81 256 B);
#  - a4 = 64: page program at a0 from BUF: CRC32 of BUF must equal a5 (else nothing is written, a0 = 2), then the
#    page is written (command a2 = 0x02) and read back through the flash controller (fast read 0x0b) and compared with
#    BUF (a0 = 3 if it differs).
# The flash controller sequence (R8_FLASH_CTRL 0/5/21, busy = bit 7, status 0x05, WIP = bit 0, fast read 0x0b with
# 3 address + 2 dummy bytes, 4 byte reads then a 32-bit read) is the one of ch32fun funprog (funprog_ch5xx.c,
# misc/attic/ch5xx_blobs_for_minichlink/ch5xx_write_block.asm). Unlike its microblob, data does not stream through
# DMDATA0: the stand writes the page into RAM first and starts this code afterwards, so they never race.
#
# in:  a0 = flash address, a2 = command, a4 = words (0 or 64), a5 = expected CRC32 of BUF (program) / length (CRC)
# out: a0 = 0 done, 1 flash busy too long, 2 BUF damaged on the way, 3 flash differs after programming
#      (then a1 = BUF address of the first differing word, s1 = the word read from flash)
# a2, a4, a5 are kept: the stand sets them once for all pages.
    .equ FLASH, 0x40001800
    .equ BUF,   0x20000400
    .text
    .globl _start
_start:
    li   a3, FLASH
    li   a1, BUF
    beqz a2, crc_mem
    beqz a4, op
    # CRC32 (zlib) of BUF must be a5
    mv   t1, a1
    addi t3, a1, 256
    jal  t6, crc
    beq  t0, a5, op
    li   a0, 2
    ebreak
op:
    mv   s0, a0                  # keep the address for the read back
    # write enable (0x06)
    sb   zero, 6(a3)
    li   t0, 5
    sb   t0, 6(a3)
    li   t0, 6
    sb   t0, 4(a3)
1:  lb   t0, 6(a3)
    bltz t0, 1b
    sb   zero, 6(a3)
    # command and 3 address bytes
    li   t0, 5
    sb   t0, 6(a3)
    sb   a2, 4(a3)
    mv   t3, a0
    li   t1, 3
2:  srli t0, t3, 16
    andi t0, t0, 0xff
3:  lb   t2, 6(a3)
    bltz t2, 3b
    sb   t0, 4(a3)
    slli t3, t3, 8
    addi t1, t1, -1
    bnez t1, 2b
    # data: a word into R32_FLASH_DATA, then 4 byte shifts (R8_FLASH_CTRL = 21)
    mv   t4, a1
    mv   t5, a4
4:  beqz t5, 6f
    lw   t0, 0(t4)
40: lb   t2, 6(a3)                # wait until the controller is idle (the last address byte or data byte is
    bltz t2, 40b                 # still shifting out): a word written meanwhile is lost (22.12.2026)
    sw   t0, 0(a3)
    li   t1, 4
5:  lb   t2, 6(a3)
    bltz t2, 5b
    li   t2, 21
    sb   t2, 6(a3)
    addi t1, t1, -1
    bnez t1, 5b
    addi t4, t4, 4
    addi t5, t5, -1
    j    4b
    # end of command: the flash starts programming / erasing
6:  lb   t0, 6(a3)
    bltz t0, 6b
    sb   zero, 6(a3)
    # read status (0x05) until WIP = 0
    li   t1, 0x2000000
7:  sb   zero, 6(a3)
    li   t0, 5
    sb   t0, 6(a3)
    sb   t0, 4(a3)
8:  lb   t2, 6(a3)
    bltz t2, 8b
    lbu  t3, 4(a3)
9:  lb   t2, 6(a3)
    bltz t2, 9b
    lb   t3, 4(a3)
10: lb   t2, 6(a3)
    bltz t2, 10b
    sb   zero, 6(a3)
    andi t3, t3, 1
    beqz t3, 11f
    addi t1, t1, -1
    bnez t1, 7b
    li   a0, 1
    ebreak
11: beqz a4, done
    # read back: fast read (0x0b), 3 address bytes + 2 dummy, then words
    sb   zero, 6(a3)
    li   t0, 5
    sb   t0, 6(a3)
    li   t0, 0x0b
    sb   t0, 4(a3)
    mv   t3, s0
    li   t1, 5
12: srli t0, t3, 16
    andi t0, t0, 0xff
13: lb   t2, 6(a3)
    bltz t2, 13b
    sb   t0, 4(a3)
    slli t3, t3, 8
    addi t1, t1, -1
    bnez t1, 12b
    mv   t4, a1
    mv   t5, a4
    li   t6, 0                   # differs
14: li   t1, 4
15: lb   t2, 6(a3)
    bltz t2, 15b
    lb   t2, 4(a3)
    addi t1, t1, -1
    bnez t1, 15b
    lw   t0, 0(a3)
    lw   t2, 0(t4)
    beq  t0, t2, 16f
    bnez t6, 16f
    li   t6, 1
    mv   a1, t4                  # first difference: BUF address in a1, flash word in s1 (for the stand's report)
    mv   s1, t0
16: addi t4, t4, 4
    addi t5, t5, -1
    bnez t5, 14b
17: lb   t2, 6(a3)
    bltz t2, 17b
    sb   zero, 6(a3)
    beqz t6, done
    li   a0, 3
    ebreak
done:
    li   a0, 0
    ebreak
crc_mem:
    mv   t1, a0
    add  t3, a0, a5
    jal  t6, crc
    mv   a0, t0
    ebreak

# CRC32 (zlib) of bytes [t1, t3) -> t0; four bits at a time from a 16-entry table. Uses t2, t4, t5; returns via t6.
crc:
    li   t0, -1
    la   t4, crc_table
1:  beq  t1, t3, 3f
    lbu  t2, 0(t1)
    xor  t0, t0, t2
    li   t5, 2
2:  andi t2, t0, 15
    slli t2, t2, 2
    add  t2, t2, t4
    lw   t2, 0(t2)
    srli t0, t0, 4
    xor  t0, t0, t2
    addi t5, t5, -1
    bnez t5, 2b
    addi t1, t1, 1
    j    1b
3:  not  t0, t0
    jr   t6

    .balign 4
crc_table:
    .word 0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C
    .word 0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C, 0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C
