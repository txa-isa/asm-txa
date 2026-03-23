; Saturating sum of 4 signed 16-bit samples.
;
; Input:  R0 = pointer to 4-element signed word array
; Output: R1 = clamped sum (saturates to 0x7FFF or 0x8000)
; Clobbers: R2

    .org 0x0000

sat_sum4:
    SSAT                    ; enable saturating arithmetic (SR[SAT] = 1)
    CLR   R1                ; accumulator = 0
    LDW   R2, [R0, #0]      ; sample[0] (word offset 0)
    ADD   R1, R1, R2
    LDW   R2, [R0, #1]      ; sample[1] (word offset 1 = byte offset 2)
    ADD   R1, R1, R2
    LDW   R2, [R0, #2]      ; sample[2]
    ADD   R1, R1, R2
    LDW   R2, [R0, #3]      ; sample[3]
    ADD   R1, R1, R2
    CSAT                    ; disable saturating arithmetic
    RET
