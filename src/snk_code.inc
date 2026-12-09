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
        MOV AL, SNK_BodyX[SI]
    CMP AL, SNK_BodyX[SI-1]
    JNE SNK_MS_Erase
    MOV AL, SNK_BodyY[SI]
    CMP AL, SNK_BodyY[SI-1]
    JE SNK_MS_Shift             ; just grew: skip erasing tail
SNK_MS_Erase:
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
; SNK_HandleKey
;   Updates (SNK_DirX, SNK_DirY) from AX (AH=scan code, AL=ASCII).
;   Prevents instant 180-degree reversal.
; ----------------------------------------------------------------------------
SNK_HandleKey PROC
    ; UP: scan code 48h, 'W', or 'w'
    CMP AH, ENG_SCAN_UP
    JE SNK_HK_Up
    CMP AL, 'W'
    JE SNK_HK_Up
    CMP AL, 'w'
    JE SNK_HK_Up

    ; DOWN: scan code 50h, 'S', or 's'
    CMP AH, ENG_SCAN_DOWN
    JE SNK_HK_Down
    CMP AL, 'S'
    JE SNK_HK_Down
    CMP AL, 's'
    JE SNK_HK_Down

    ; LEFT: scan code 4Bh, 'A', or 'a'
    CMP AH, ENG_SCAN_LEFT
    JE SNK_HK_Left
    CMP AL, 'A'
    JE SNK_HK_Left
    CMP AL, 'a'
    JE SNK_HK_Left

    ; RIGHT: scan code 4Dh, 'D', or 'd'
    CMP AH, ENG_SCAN_RGHT
    JE SNK_HK_Right
    CMP AL, 'D'
    JE SNK_HK_Right
    CMP AL, 'd'
    JE SNK_HK_Right
    RET

SNK_HK_Up:
    CMP SNK_DirY, 1
    JE SNK_HK_Done
    MOV SNK_DirX, 0
    MOV SNK_DirY, -1
    RET

SNK_HK_Down:
    CMP SNK_DirY, -1
    JE SNK_HK_Done
    MOV SNK_DirX, 0
    MOV SNK_DirY, 1
    RET

SNK_HK_Left:
    CMP SNK_DirX, 1
    JE SNK_HK_Done
    MOV SNK_DirX, -1
    MOV SNK_DirY, 0
    RET

SNK_HK_Right:
    CMP SNK_DirX, -1
    JE SNK_HK_Done
    MOV SNK_DirX, 1
    MOV SNK_DirY, 0
SNK_HK_Done:
    RET
SNK_HandleKey ENDP

; ----------------------------------------------------------------------------
; SNK_SpawnFood
;   Picks random (SNK_FoodX, SNK_FoodY) inside arena (X: 1..78, Y: 2..23)
;   that does not overlap the snake, and draws it in red.
; ----------------------------------------------------------------------------
SNK_SpawnFood PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

SNK_SF_Try:
    MOV AX, 78                  ; 0..77 -> +1 = 1..78
    CALL ENG_RandRange
    INC AL
    MOV SNK_FoodX, AL

    MOV AX, 22                  ; 0..21 -> +2 = 2..23
    CALL ENG_RandRange
    ADD AL, 2
    MOV SNK_FoodY, AL

    ; Make sure food isn't on the snake
    MOV CX, SNK_Len
    XOR SI, SI
SNK_SF_Check:
    MOV AL, SNK_BodyX[SI]
    CMP AL, SNK_FoodX
    JNE SNK_SF_Next
    MOV AL, SNK_BodyY[SI]
    CMP AL, SNK_FoodY
    JE SNK_SF_Try               ; overlap -> try again
SNK_SF_Next:
    INC SI
    LOOP SNK_SF_Check

    ; Draw food
    MOV DL, SNK_FoodX
    MOV DH, SNK_FoodY
    MOV AL, ENG_CH_SQ
    MOV BL, ENG_COL_RED
    CALL ENG_PutChar

    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
SNK_SpawnFood ENDP

; ----------------------------------------------------------------------------
; SNK_CheckFood
;   If head == food: +10 score, beep, grow snake, spawn new food.
; ----------------------------------------------------------------------------
SNK_CheckFood PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    MOV AL, SNK_BodyX
    CMP AL, SNK_FoodX
    JNE SNK_CF_Done
    MOV AL, SNK_BodyY
    CMP AL, SNK_FoodY
    JNE SNK_CF_Done

    ; Add +10 score & redraw HUD
    ADD SNK_Score, 10
    MOV AX, SNK_Score
    MOV DL, 9
    MOV DH, 0
    MOV BL, ENG_COL_WHITE
    CALL ENG_PrintNum

    ; Beep!
    MOV AX, 1600
    MOV CX, 20
    CALL ENG_Beep

    ; Grow snake (duplicate tail; SNK_MoveSnake will skip erasing it)
    MOV SI, SNK_Len
    CMP SI, SNK_MAXLEN
    JAE SNK_CF_Spawn
    MOV AL, SNK_BodyX[SI-1]
    MOV SNK_BodyX[SI], AL
    MOV AL, SNK_BodyY[SI-1]
    MOV SNK_BodyY[SI], AL
    INC SNK_Len
    CMP SNK_Score, 100
    JNE SNK_CF_Spawn
    CALL SNK_Jumpscare
SNK_CF_Spawn:
    CALL SNK_SpawnFood

SNK_CF_Done:
    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
SNK_CheckFood ENDP

; ----------------------------------------------------------------------------
; SNK_CheckCollision
;   Checks if head hit a wall or the snake's own body.
;   Output: AL = 1 if crashed, 0 if safe.
; ----------------------------------------------------------------------------
SNK_CheckCollision PROC
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    ; 1. Wall check (playable area: X = 1..78, Y = 2..23)
    MOV AL, SNK_BodyX
    CMP AL, 1
    JB SNK_CC_Hit
    CMP AL, 78
    JA SNK_CC_Hit

    MOV AL, SNK_BodyY
    CMP AL, 2
    JB SNK_CC_Hit
    CMP AL, 23
    JA SNK_CC_Hit

    ; 2. Self-collision check (compare head against segments 1 .. SNK_Len-1)
    MOV CX, SNK_Len
    DEC CX
    CMP CX, 0
    JE SNK_CC_Safe
    MOV SI, 1
SNK_CC_Loop:
    MOV AL, SNK_BodyX
    CMP AL, SNK_BodyX[SI]
    JNE SNK_CC_Next
    MOV AL, SNK_BodyY
    CMP AL, SNK_BodyY[SI]
    JE SNK_CC_Hit
SNK_CC_Next:
    INC SI
    LOOP SNK_CC_Loop

SNK_CC_Safe:
    XOR AL, AL
    JMP SNK_CC_Done

SNK_CC_Hit:
    MOV AX, 4000                ; low crash tone
    MOV CX, 150
    CALL ENG_Beep
    MOV AL, 1

SNK_CC_Done:
    POP SI
    POP DX
    POP CX
    POP BX
    RET
SNK_CheckCollision ENDP
; ----------------------------------------------------------------------------
; SNK_Jumpscare
;   Easter egg at 20 foods (200 pts): flashes screen, draws blinking skull,
;   plays spooky tones, then redraws the game arena so play continues.
; ----------------------------------------------------------------------------
SNK_Jumpscare PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    ; Flash red -> black -> red
    MOV BH, 4Ch
    CALL ENG_ClearScreen
    MOV AX, 500
    MOV CX, 70
    CALL ENG_Beep

    MOV BH, ENG_COL_NORM
    CALL ENG_ClearScreen
    MOV AX, 300
    MOV CX, 70
    CALL ENG_Beep

    MOV BH, 4Ch
    CALL ENG_ClearScreen
    MOV AX, 200
    MOV CX, 90
    CALL ENG_Beep

    ; Draw skull in blinking red on black
    MOV BH, ENG_COL_NORM
    CALL ENG_ClearScreen

    MOV BL, ENG_COL_BLRED
    MOV DL, 29
    MOV DH, 7
    MOV SI, OFFSET SNK_Scare1
    CALL ENG_DrawText
    INC DH
    MOV SI, OFFSET SNK_Scare2
    CALL ENG_DrawText
    INC DH
    MOV SI, OFFSET SNK_Scare3
    CALL ENG_DrawText
    INC DH
    MOV SI, OFFSET SNK_Scare4
    CALL ENG_DrawText
    INC DH
    MOV SI, OFFSET SNK_Scare5
    CALL ENG_DrawText
    INC DH
    MOV SI, OFFSET SNK_Scare6
    CALL ENG_DrawText
    ADD DH, 2
    MOV BL, ENG_COL_BLYEL
    MOV SI, OFFSET SNK_Scare7
    CALL ENG_DrawText

    ; Scary screech + pause
    MOV AX, 180
    MOV CX, 150
    CALL ENG_Beep
    MOV AX, 6000
    MOV CX, 200
    CALL ENG_Beep
    MOV AX, 1000
    CALL ENG_Delay
    CALL ENG_FlushKeys

    ; Redraw clean arena, HUD, and snake
    MOV BH, ENG_COL_NORM
    CALL ENG_ClearScreen

    MOV DL, 0
    MOV DH, 1
    MOV CL, 80
    MOV CH, 24
    MOV BL, ENG_COL_GREEN
    CALL ENG_DrawBox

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

    CALL SNK_DrawSnake

    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
SNK_Jumpscare ENDP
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
    CALL SNK_SpawnFood

    CALL ENG_FlushKeys

    ; 3. Game loop (movement comes in step 3)
SNK_Loop:
    CALL ENG_GetKey
    CMP AX, 0
    JE SNK_Tick

    CMP AL, ENG_KEY_ESC
    JE SNK_Done
    CALL SNK_HandleKey
    
SNK_Tick:
    CALL SNK_MoveSnake
    CALL SNK_CheckCollision
    CMP AL, 1
    JE SNK_Done
    CALL SNK_CheckFood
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