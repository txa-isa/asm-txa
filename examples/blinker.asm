; LED blinker — toggles bit 0 of a memory-mapped I/O port and loops.
;
; Hardware assumptions:
;   0xFF00 — output register (byte-accessible)
;
; Registers: R0 = port address, R1 = scratch, R2 = delay counter

.equ IO_PORT,     0xFF00
.equ DELAY_COUNT, 1000

    .org 0x0000

; Interrupt vector table
    .dw _start          ; RESET
    .dw nmi_handler     ; NMI
    .dw default_irq     ; IRQ0
    .dw default_irq     ; IRQ1
    .dw default_irq     ; IRQ2
    .dw default_irq     ; IRQ3
    .dw default_irq     ; IRQ4
    .dw default_irq     ; IRQ5
    .dw default_irq     ; IRQ6
    .dw default_irq     ; IRQ7

_start:
    MOVL  R0, #0x00
    MOVH  R0, #0xFF         ; R0 = IO_PORT (0xFF00)

.blink:
    LOADB R1, [R0]          ; read current output byte
    XORI  R1, R1, #0x01     ; toggle bit 0
    STOREB [R0], R1         ; write back

    MOVL  R2, #0xE8
    MOVH  R2, #0x03         ; R2 = 1000 (DELAY_COUNT)
.delay:
    SUBI  R2, R2, #1
    BNE   .delay

    JMP   .blink

default_irq:
    RETI

nmi_handler:
    RETI
