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

; ----------------------------------------------------------------------------
; SNK_DrawSnake
;   Draws every snake segment. Head (segment 0) = yellow, body = green.
; ----------------------------------------------------------------------------
SNK_DrawSnake PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    MOV CX, SNK_Len             ; how many segments to draw
    XOR SI, SI                  ; SI = segment index (0 = head)
SNK_DS_Loop:
    MOV DL, SNK_BodyX[SI]       ; column of this segment
    MOV DH, SNK_BodyY[SI]       ; row of this segment
    MOV AL, ENG_CH_BLOCK        ; solid block character
    MOV BL, ENG_COL_GREEN       ; body color
    CMP SI, 0
    JNE SNK_DS_Put
    MOV BL, ENG_COL_YEL         ; head color
SNK_DS_Put:
    CALL ENG_PutChar
    INC SI
    LOOP SNK_DS_Loop

    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
SNK_DrawSnake ENDP
; ----------------------------------------------------------------------------
; SNK_MoveSnake
;   Moves the snake one step in (SNK_DirX, SNK_DirY).
;   Erases the old tail, shifts the body, moves and draws the head.
; ----------------------------------------------------------------------------
SNK_MoveSnake PROC
    PUSH AX
    PUSH BX
    PUSH DX
    PUSH SI

    ; 1. Erase the tail (last segment)
    MOV SI, SNK_Len
    DEC SI                      ; SI = index of last segment
    MOV DL, SNK_BodyX[SI]
    MOV DH, SNK_BodyY[SI]
    MOV AL, ' '
    MOV BL, ENG_COL_NORM
    CALL ENG_PutChar

    ; 2. Shift body: each segment takes the place of the one in front
SNK_MS_Shift:
    CMP SI, 0
    JE SNK_MS_Head
    MOV AL, SNK_BodyX[SI-1]
    MOV SNK_BodyX[SI], AL
    MOV AL, SNK_BodyY[SI-1]
    MOV SNK_BodyY[SI], AL
    DEC SI
    JMP SNK_MS_Shift

    ; 3. Move the head one step
SNK_MS_Head:
    MOV AL, SNK_BodyX
    ADD AL, SNK_DirX
    MOV SNK_BodyX, AL
    MOV AL, SNK_BodyY
    ADD AL, SNK_DirY
    MOV SNK_BodyY, AL

    ; 4. Old head becomes green body, new head is yellow
    MOV DL, SNK_BodyX+1
    MOV DH, SNK_BodyY+1
    MOV AL, ENG_CH_BLOCK
    MOV BL, ENG_COL_GREEN
    CALL ENG_PutChar

    MOV DL, SNK_BodyX
    MOV DH, SNK_BodyY
    MOV BL, ENG_COL_YEL
    CALL ENG_PutChar

    POP SI
    POP DX
    POP BX
    POP AX
    RET
SNK_MoveSnake ENDP

; ----------------------------------------------------------------------------
; SNK_Play - main Snake entry point
; ----------------------------------------------------------------------------
SNK_Play PROC
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    ; 1. Reset game state on every call
    MOV SNK_Score, 0
    MOV SNK_Len, 3
    MOV SNK_DirX, 1             ; start moving right
    MOV SNK_DirY, 0
    MOV SNK_Speed, 100

    ; Snake starts in the middle: head (40,12), body (39,12), (38,12)
    MOV SNK_BodyX, 40
    MOV SNK_BodyX+1, 39
    MOV SNK_BodyX+2, 38
    MOV SNK_BodyY, 12
    MOV SNK_BodyY+1, 12
    MOV SNK_BodyY+2, 12

    ; 2. Draw the screen
    MOV BH, ENG_COL_NORM
    CALL ENG_ClearScreen

    ; Arena border: row 1 to row 24, full width
    MOV DL, 0
    MOV DH, 1
    MOV CL, 80
    MOV CH, 24
    MOV BL, ENG_COL_GREEN
    CALL ENG_DrawBox

    ; Top bar (row 0): SCORE and ESC hint
    MOV DL, 2
    MOV DH, 0
    MOV BL, ENG_COL_GREEN
    MOV SI, OFFSET SNK_ScoreLbl
    CALL ENG_DrawText

    MOV AX, SNK_Score
    MOV DL, 9
    MOV DH, 0
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    MOV DL, 30
    MOV DH, 0
    MOV BL, ENG_COL_CYAN
    MOV SI, OFFSET SNK_Msg3
    CALL ENG_DrawText

    ; Draw the snake
    CALL SNK_DrawSnake

    CALL ENG_FlushKeys

    ; 3. Game loop (movement comes in step 3)
SNK_Loop:
    CALL ENG_GetKey
    CMP AX, 0
    JE SNK_Tick

    CMP AL, ENG_KEY_ESC
    JE SNK_Done

SNK_Tick:
    CALL SNK_MoveSnake
    MOV AX, SNK_Speed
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