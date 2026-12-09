; ============================================================================
; src\snk_code.inc - Snake Game Code (Prefix: SNK_) - Member 2
; ============================================================================
; Contract:
;   - Entry point: SNK_Play
;   - Must reset all SNK_* game state on every call (replay-safe).
;   - Must support ESC to quit cleanly.
;   - Must preserve all modified registers EXCEPT AX.
;   - Must return final unsigned 16-bit score in AX.
; ============================================================================

SNK_Play PROC
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    ; 1. Reset game state on every call
    MOV SNK_Score, 0

    ; 2. Draw starter arena screen
    MOV BH, ENG_COL_NORM
    CALL ENG_ClearScreen

    MOV DL, 0
    MOV DH, 0
    MOV CL, 80
    MOV CH, 25
    MOV BL, ENG_COL_GREEN
    CALL ENG_DrawBox

    MOV DL, 25
    MOV DH, 4
    MOV BL, ENG_COL_YEL
    MOV SI, OFFSET SNK_Title
    CALL ENG_DrawText

    MOV DL, 28
    MOV DH, 8
    MOV BL, ENG_COL_CYAN
    MOV SI, OFFSET SNK_Msg1
    CALL ENG_DrawText

    MOV DL, 22
    MOV DH, 11
    MOV BL, ENG_COL_WHITE
    MOV SI, OFFSET SNK_Msg2
    CALL ENG_DrawText

    MOV DL, 19
    MOV DH, 13
    MOV BL, ENG_COL_BLYEL
    MOV SI, OFFSET SNK_Msg3
    CALL ENG_DrawText

    MOV DL, 33
    MOV DH, 17
    MOV BL, ENG_COL_GREEN
    MOV SI, OFFSET SNK_ScoreLbl
    CALL ENG_DrawText

    MOV AX, SNK_Score
    MOV DL, 40
    MOV DH, 17
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    CALL ENG_FlushKeys

    ; 3. Non-blocking game loop (replace with Snake movement/food/collision)
SNK_Loop:
    CALL ENG_GetKey
    CMP AX, 0
    JE SNK_Tick

    CMP AL, ENG_KEY_ESC
    JE SNK_Done

    CMP AL, ENG_KEY_SPACE
    JNE SNK_Tick

    ADD SNK_Score, 10
    MOV AX, SNK_Score
    MOV DL, 40
    MOV DH, 17
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    MOV AX, 1600
    MOV CX, 30
    CALL ENG_Beep

SNK_Tick:
    MOV AX, 50                  ; ~20 FPS pacing
    CALL ENG_Delay
    JMP SNK_Loop

SNK_Done:
    MOV AX, SNK_Score           ; Return final score in AX

    POP SI
    POP DX
    POP CX
    POP BX
    RET
SNK_Play ENDP
