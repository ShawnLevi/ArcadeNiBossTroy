; ============================================================================
; src\brk_code.inc - Breakout Game Code (Prefix: BRK_) - Member 3
; ============================================================================
; Contract:
;   - Entry point: BRK_Play
;   - Must reset all BRK_* game state on every call (replay-safe).
;   - Must support ESC to quit cleanly.
;   - Must preserve all modified registers EXCEPT AX.
;   - Must return final unsigned 16-bit score in AX.
; ============================================================================

BRK_Play PROC
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    ; 1. Reset game state on every call
    MOV BRK_Score, 0

    ; 2. Draw starter arena screen
    MOV BH, ENG_COL_NORM
    CALL ENG_ClearScreen

    MOV DL, 0
    MOV DH, 0
    MOV CL, 80
    MOV CH, 25
    MOV BL, ENG_COL_CYAN
    CALL ENG_DrawBox

    MOV DL, 22
    MOV DH, 4
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET BRK_Title
    CALL ENG_DrawText

    MOV DL, 27
    MOV DH, 8
    MOV BL, ENG_COL_CYAN
    MOV SI, OFFSET BRK_Msg1
    CALL ENG_DrawText

    MOV DL, 22
    MOV DH, 11
    MOV BL, ENG_COL_WHITE
    MOV SI, OFFSET BRK_Msg2
    CALL ENG_DrawText

    MOV DL, 19
    MOV DH, 13
    MOV BL, ENG_COL_BLYEL
    MOV SI, OFFSET BRK_Msg3
    CALL ENG_DrawText

    MOV DL, 33
    MOV DH, 17
    MOV BL, ENG_COL_CYAN
    MOV SI, OFFSET BRK_ScoreLbl
    CALL ENG_DrawText

    MOV AX, BRK_Score
    MOV DL, 40
    MOV DH, 17
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    CALL ENG_FlushKeys

    ; 3. Non-blocking game loop (replace with paddle/ball/brick physics)
BRK_Loop:
    CALL ENG_GetKey
    CMP AX, 0
    JE BRK_Tick

    CMP AL, ENG_KEY_ESC
    JE BRK_Done

    CMP AL, ENG_KEY_SPACE
    JNE BRK_Tick

    ADD BRK_Score, 10
    MOV AX, BRK_Score
    MOV DL, 40
    MOV DH, 17
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    MOV AX, 1400
    MOV CX, 30
    CALL ENG_Beep

BRK_Tick:
    MOV AX, 50                  ; ~20 FPS pacing
    CALL ENG_Delay
    JMP BRK_Loop

BRK_Done:
    MOV AX, BRK_Score           ; Return final score in AX

    POP SI
    POP DX
    POP CX
    POP BX
    RET
BRK_Play ENDP
