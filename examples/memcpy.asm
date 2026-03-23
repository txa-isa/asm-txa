; Word-aligned memory copy.
;
; Input:  R0 = source pointer (word-aligned)
;         R1 = destination pointer (word-aligned)
;         R2 = word count
; Clobbers: R3

    .org 0x0000

memcpy_w:
    TST   R2
    BEQ   .done
.loop:
    LOAD  R3, [R0]          ; load one word from source
    STORE [R1], R3          ; store to destination
    ADDI  R0, R0, #2        ; src++
    ADDI  R1, R1, #2        ; dst++
    DEC   R2                ; count--
    BNE   .loop
.done:
    RET
