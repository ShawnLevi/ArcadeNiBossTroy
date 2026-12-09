; ============================================================================
; src\tet_code.inc - Tetris Game Code (Prefix: TET_) - Member 4 (+ optional 5)
; ============================================================================
; Contract:
;   - Entry point: TET_Play
;   - Must reset all TET_* game state on every call (replay-safe).
;   - Must support ESC to quit cleanly.
;   - Must preserve all modified registers EXCEPT AX.
;   - Must return final unsigned 16-bit score in AX.
; ============================================================================

TET_Play PROC
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    ; 1. Reset game state on every call
    MOV TET_Score, 0

    ; 2. Draw starter arena screen
    MOV BH, ENG_COL_NORM
    CALL ENG_ClearScreen

    MOV DL, 0
    MOV DH, 0
    MOV CL, 80
    MOV CH, 25
    MOV BL, ENG_COL_MAG
    CALL ENG_DrawBox

    MOV DL, 24
    MOV DH, 4
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET TET_Title
    CALL ENG_DrawText

    MOV DL, 28
    MOV DH, 8
    MOV BL, ENG_COL_CYAN
    MOV SI, OFFSET TET_Msg1
    CALL ENG_DrawText

    MOV DL, 22
    MOV DH, 11
    MOV BL, ENG_COL_WHITE
    MOV SI, OFFSET TET_Msg2
    CALL ENG_DrawText

    MOV DL, 19
    MOV DH, 13
    MOV BL, ENG_COL_BLYEL
    MOV SI, OFFSET TET_Msg3
    CALL ENG_DrawText

    MOV DL, 33
    MOV DH, 17
    MOV BL, ENG_COL_MAG
    MOV SI, OFFSET TET_ScoreLbl
    CALL ENG_DrawText

    MOV AX, TET_Score
    MOV DL, 40
    MOV DH, 17
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    CALL ENG_FlushKeys

    ; 3. Non-blocking game loop (replace with piece gravity/input/line clear)
TET_Loop:
    CALL ENG_GetKey
    CMP AX, 0
    JE TET_Tick

    CMP AL, ENG_KEY_ESC
    JE TET_Done

    CMP AL, ENG_KEY_SPACE
    JNE TET_Tick

    ADD TET_Score, 10
    MOV AX, TET_Score
    MOV DL, 40
    MOV DH, 17
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    MOV AX, 1200
    MOV CX, 30
    CALL ENG_Beep

TET_Tick:
    MOV AX, 50                  ; ~20 FPS pacing
    CALL ENG_Delay
    JMP TET_Loop

TET_Done:
    MOV AX, TET_Score           ; Return final score in AX

    POP SI
    POP DX
    POP CX
    POP BX
    RET
TET_Play ENDP
