; Compute the sum of N 16-bit elements.
;
; Input:  R0 = pointer to array (word-aligned)
;         R1 = N (element count)
; Output: R2 = sum (lower 16 bits, wraps on overflow)
; Clobbers: R3

    .org 0x0000

array_sum:
    CLR   R2                ; sum = 0
.loop:
    TST   R1                ; test N against zero
    BEQ   .done             ; if N == 0, we are finished
    LOAD  R3, [R0]          ; R3 = MEM[ptr]
    ADD   R2, R2, R3        ; sum += element
    ADDI  R0, R0, #2        ; ptr += 2 (advance by one word)
    DEC   R1                ; N--
    JMP   .loop
.done:
    RET
