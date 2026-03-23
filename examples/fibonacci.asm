; Fibonacci: compute the first N Fibonacci numbers and store them in an array.
;
; Input:  R0 = destination array pointer (word-aligned)
;         R1 = N (count, must be >= 2)
; Output: array filled with F(0)=0, F(1)=1, F(2)=1, F(3)=2, ...
; Clobbers: R2, R3, R4

    .org 0x0000

fibonacci:
    CLR   R2                ; R2 = F(n-2) = 0
    MOVL  R3, #1            ; R3 = F(n-1) = 1

    STORE [R0], R2          ; array[0] = 0
    ADDI  R0, R0, #2
    SUBI  R1, R1, #1        ; N--
    BEQ   .done             ; if N == 1, done

    STORE [R0], R3          ; array[1] = 1
    ADDI  R0, R0, #2
    SUBI  R1, R1, #1        ; N--
    BEQ   .done

.loop:
    ADD   R4, R2, R3        ; R4 = F(n) = F(n-2) + F(n-1)
    STORE [R0], R4          ; array[i] = F(n)
    ADDI  R0, R0, #2
    MOV   R2, R3            ; F(n-2) = F(n-1)
    MOV   R3, R4            ; F(n-1) = F(n)
    SUBI  R1, R1, #1        ; N--
    BNE   .loop

.done:
    RET
