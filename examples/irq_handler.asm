; Minimal system initialisation with an IRQ0 handler.
;
; The IVT lives at 0x0000. On reset, execution starts at _start.
; IRQ0 reads a byte from the device at 0xFF00 and acknowledges it.
; All other interrupts use the default (RETI) handler.

.equ DEVICE_STATUS, 0xFF00

    .org 0x0000

; Interrupt vector table (10 entries × 2 bytes each)
    .dw _start
    .dw nmi_handler
    .dw irq0_handler
    .dw default_handler
    .dw default_handler
    .dw default_handler
    .dw default_handler
    .dw default_handler
    .dw default_handler
    .dw default_handler

_start:
    SEI                     ; enable interrupts
    JMP   main

default_handler:
    RETI

nmi_handler:
    RETI

; IRQ0 handler — runs in register bank 1, no save/restore needed.
irq0_handler:
    MOVL  R0, #0x00
    MOVH  R0, #0xFF         ; R0 = DEVICE_STATUS (0xFF00)
    LOADB R1, [R0]          ; read device status byte
    MOVL  R2, #0x01
    STOREB [R0], R2         ; acknowledge interrupt
    RETI

main:
    CLR   R0
.loop:
    INC   R0
    JMP   .loop
